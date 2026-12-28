#include "plant.h"
#include "../names.h"

#include <float.h>
#include <stddef.h>

enum {
    SIDE_STEPS = (int)NAME_SIDESTEPS,
    SIDE_STEPS_AT_NET = NAME_IDLE,
    FAMILY_TURNS_OUT = (int)NAME_PAM__SWING_ANIMATION__ANIMATION_DB__ROT_Y_BASIC_TRANSITION
};

enum { EVENT_STANDS = NAME_PREPARATION, EVENT_HITS = NAME_EVENT_RACKET, HALF_FADE = 10, TRY_EVERY = 5 };

typedef struct Try {
    const Clip *clip;
    const Door *door;
    float enter, arrives;
    Spot way, all;
} Try;

static const StepsAfter *steps_after(const StepList *l, uint32_t name)
{
    for (int i = 0; i < l->count; ++i)
        if (l->after[i].name == name) return &l->after[i];
    return NULL;
}

static bool goes_sideways(const Library *lib, const Clip *c)
{
    if (c->set == NO_SET) return false;
    const uint32_t set = lib->sets[c->setup][c->set].name;
    return set == (uint32_t)SIDE_STEPS || set == SIDE_STEPS_AT_NET;
}

// Where to enter so that the same foot comes next. False: these feet do not fit.
static bool enter_in_step(const Door *in, bool has_step, float step, float *enter)
{
    if (!has_step || !in->steps_count) {
        *enter = in->last;
        return true;
    }
    const CyclePart *p = &in->steps[0];
    if (p->at_from >= step || step >= p->at_to) return false;
    *enter = between(p->from, p->to, (step - p->at_from) / (p->at_to - p->at_from));
    return true;
}

// A moment at which what plays may be left.
typedef struct Leaving {
    int layer;
    const Layer *plays;
    const Door *out;
    int ticks; // from now
} Leaving;

static bool try_clip(const Clip *c, int door, const Leaving *from, float step, const PlantView *with, Try *out)
{
    *out = (Try){ .clip = c, .door = &c->doors[door] };
    if (!enter_in_step(out->door, from->out->steps_count > 0, step, &out->enter)) return false;
    const bool hits = c->swing != NO_SWING;
    const ClipEvent *e = clip_event(c, hits ? EVENT_HITS : EVENT_STANDS);
    if (!e) return false;
    const float faded = (float)HALF_FADE / clip_length(c);
    const PathPoint p = travel_between(with->ground, c->motion->recording, faded + out->enter, e->phase);
    const bool turns = c->family == (uint32_t)FAMILY_TURNS_OUT;
    out->way = spot_scale((Spot){ p.side, 0.0f, with->mirror * p.ahead }, with->ground->size);
    if (turns) out->way = spot_turned(out->way, from->plays->mix.by[1]);
    out->all = out->way;
    if (hits) {
        Spot racket = with->spots[(short)c->swing + with->stance];
        racket.z *= with->mirror;
        racket = spot_scale(racket, with->ground->size);
        if (turns) racket = spot_turned(racket, from->plays->mix.by[1]);
        out->all = spot_add(out->way, racket);
    }
    out->arrives = (float)(from->ticks + HALF_FADE) + ((e->phase - out->enter) - faded) * c->frames;
    return true;
}

// 40 cm more for the longest.
static float allowed(float far, float least)
{
    const float share = within(far - 150.0f, 0.0f, 450.0f) * (1.0f / 450.0f);
    return at_least(share * 40.0f + 60.0f, least);
}

static bool is_good(const Try *t, Spot off, const PlantWish *w)
{
    float x = w->off_x, z = w->off_z;
    if (t->clip->swing == NO_SWING) {
        const float far = spot_length(t->way);
        x = allowed(far, x);
        z = allowed(far, z);
    }
    return fabsf(off.x) < x && fabsf(off.z) < z && t->arrives < w->latest && w->earliest < t->arrives;
}

// The moments, first to last, at which a run may be left: while its door is open.
static void find_moments(const FeetAhead *way, float opens, float shuts, int *first, int *last)
{
    *first = *last = way->count - 1;
    if (opens >= shuts) return;
    int k = 0;
    while (k < way->count && opens >= way->clocks[k]) ++k;
    if (k < way->count) *first = k;
    k = *first;
    while (k < way->count && shuts >= way->clocks[k]) ++k;
    if (k < way->count) *last = k;
}

// Every clip that may come after what plays, when it is left at this moment.
static void try_steps(
    Choosing *c, const StepsAfter *after, const Leaving *from, const PlantWish *w, const PlantView *with, Planted *best)
{
    const Door *out = from->out;
    const FeetAhead *way = &with->ways[from->layer];
    const float leave = clock_to_phase(from->plays, way->clocks[from->ticks]);
    const float step = out->steps_count ? feet_within(out->steps, out->steps_count, leave) : 0.0f;
    const Foreseen f = way->at[from->ticks + HALF_FADE];
    for (int n = 0; n < after->count; ++n) {
        clips_for(c, &after->next[n].clips);
        for (int m = 0; m < c->fitting.count; ++m) {
            const Clip *clip = c->lib->clips[c->fitting.clip[m]];
            Try a;
            if (!try_clip(clip, after->next[n].door, from, step, with, &a)) continue;
            const Spot ends = spot_add(a.all, (Spot){ f.side, 0.0f, f.ahead });
            const Spot off = spot_flat(spot_sub(ends, spot_sub(w->target, with->now)));
            const float far = spot_dot(off, off);
            if (!is_good(&a, off, w) || (best->clip && far >= best->off)) continue;
            *best = (Planted){ a.clip, from->layer, leave, a.enter, far, with->tick + (int)a.arrives };
        }
    }
}

bool find_planted(Choosing *c, const StepList *list, const PlantWish *w, const PlantView *with, Planted *best)
{
    const float AHEAD = 60.0f, AHEAD_SIDEWAYS = 6.0f; // frames. A run is left later than a side step
    const Timeline *t = c->s.t;
    bool went_sideways = false;
    *best = (Planted){ .off = FLT_MAX };
    int i = current_layer(t);
    if (i == NO_LAYER) return false;
    for (; i < t->count && i < with->most_ways; ++i) {
        const Layer *l = &t->layers[i];
        const StepsAfter *after = steps_after(list, l->clip->name);
        if (!after) continue;
        const Door *out = &l->clip->doors[l->clip->door_count == 2];
        const bool sideways = goes_sideways(c->lib, l->clip);
        const float until = !sideways ? t->now + AHEAD : went_sideways ? t->now : t->now + AHEAD_SIDEWAYS;
        went_sideways |= sideways;
        int first, last;
        find_moments(&with->ways[i], at_least(t->now, phase_to_clock(l, out->from)), at_most(until, clock_at(l, door_end(out))),
            &first, &last);
        for (int k = first; k < last - HALF_FADE; k += TRY_EVERY) try_steps(c, after, &(Leaving){ i, l, out, k }, w, with, best);
    }
    return best->clip != NULL;
}
