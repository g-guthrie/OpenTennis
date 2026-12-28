// How a player stands, and what plays.
#include "live_parts.h"

#include "library.h"
#include "../names.h"

// ---- how he stands ----

static const Bone *bones_now(const Live *p) { return placed_bones((Bones *)&p->bones); } // works out what is old

const Bone *live_bones(const Live *p, int *count)
{
    *count = p->skeleton.count;
    return bones_now(p);
}

Spot live_place(const Live *p) { return p->body.place.at; }

Spot live_racket(const Live *p)
{
    const Spot STRINGS = { 54.0f, 0.0f, 0.0f };
    return bone_point(&bones_now(p)[p->stage->shelf.build.racket], STRINGS);
}

int live_build(const Live *p) { return p->stance; }

int live_ahead(const Live *p, Spot steps[MOST_WAY_AHEAD])
{
    if (!p->way_count) return 0;
    const FeetAhead *w = &p->ways[p->way_count - 1];
    const int count = w->count < MOST_WAY_AHEAD ? w->count : MOST_WAY_AHEAD;
    for (int i = 0; i < count; ++i) steps[i] = (Spot){ w->at[i].side, 0.0f, w->at[i].ahead };
    return count;
}

// ---- what plays ----

static const Clip *clip_now(const Live *p) // NULL: none
{
    const Timeline *t = &p->body.t;
    const int i = current_layer(t);
    return i < 0 || i >= t->count ? NULL : t->layers[i].clip;
}

LiveClip live_shows(const Live *p)
{
    const Clip *c = clip_now(p);
    return c ? (LiveClip){ c->index, c->swing != NO_SWING } : (LiveClip){ .number = -1 };
}

bool live_passed(const Live *p, unsigned cue)
{
    const Timeline *t = &p->body.t;
    const int i = newest_layer_showing(t->layers, t->count, t->now);
    if (i == NO_LAYER) return false;
    const Layer *l = &t->layers[i];
    for (int k = 0; k < l->clip->event_count; ++k) {
        const ClipEvent *e = &l->clip->events[k];
        if (e->name != cue || e->phase < l->phase) continue;
        const float at = phase_to_clock(l, e->phase);
        if (p->clock_before < at && at <= t->now) return true;
    }
    return false;
}

Spot live_foot(const Live *p, bool is_second) { return bones_now(p)[p->body.correct.feet[is_second]].at; }

unsigned live_plays(const Live *p)
{
    const Clip *c = clip_now(p);
    return c ? c->name : NAME_NONE;
}

unsigned live_plays_of(const Live *p)
{
    const Clip *c = clip_now(p);
    return !c || c->set == NO_SET ? 0 : p->stage->t.lib.sets[0][c->set].name; // a woman's clip is looked up here too
}

unsigned live_effort(const Live *p, int clip) { return clip < 0 ? 0 : p->stage->t.clips[clip].tags[SORT_EFFORT]; }

bool live_has_tag(const Live *p, unsigned group, unsigned tag)
{
    const Tables *t = &p->stage->t;
    const Clip *c = clip_now(p);
    Tag at;
    return c && find_tag(t->tags, t->tag_groups, group, tag, &at) && (c->tags[at.word] & at.bit);
}

float live_busy(const Live *p) { return frames_to_leave(&p->body.t); }

int live_frames_to_leave(const Live *p) { return frames_to_leave_last(&p->body.t); }

int live_to_last_door(const Live *p) { return p->body.t.count ? frames_to_last_door(&p->body.t) : NO_FRAMES; }
