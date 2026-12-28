#include "place.h"
#include "../names.h"

enum { EVENT_LANDING = NAME_PREPARATION };

void move_player(Place *p, Standing *s, uint32_t tick, const Travel *t, const Way *w)
{
    if (!p->runs) return;
    Drift *f = &s->drift;
    Spot way = { t->side, 0.0f, t->ahead };
    if (f->has_home && f->ticks_left >= 0) {
        --f->ticks_left;
        way = spot_add(way, f->each_tick);
    }
    p->at = tick >= w->first_tick && tick <= w->last_tick ? w->at[tick - w->first_tick] : spot_add(p->at, way);
    if (p->lands) p->at = spot_add(p->at, p->landing_step);
}

static int landing_layer(const Timeline *t)
{
    int i = t->count - 1;
    while (i >= 0 && !clip_event(t->layers[i].clip, EVENT_LANDING)) --i;
    return i;
}

void steer_to_landing(Place *p, const Standing *s, const Timeline *t, const WayAhead *w)
{
    const bool begins = p->lands_next;
    if (!begins && !p->lands) return;
    const int i = landing_layer(t);
    const float lands = i < 0 ? 0.0f : phase_to_clock(&t->layers[i], clip_event(t->layers[i].clip, EVENT_LANDING)->phase);
    if (!begins) {
        if (i < 0 || lands < t->now) p->lands = false;
        return;
    }
    if (i < 0) return;
    for (int k = 0; k < w->count; ++k) {
        if (lands >= w->clock[k]) continue;
        p->landing_step = spot_scale(spot_sub(spot_sub(s->landing, p->at), w->at[k]), 1.0f / (float)k);
        p->lands = true;
        p->lands_next = false;
        return;
    }
}

// A clip that repeats must bring the player back to where they stood the first time.
void keep_from_drifting(Place *p, Drift *f, const Timeline *t, Plays was, Plays is)
{
    enum { TICKS_BACK = 20 };

    if (was.serial == is.serial || was.serial == NO_LAYER || is.serial == NO_LAYER) return;
    const Clip *before = t->layers[was.layer].clip, *now = t->layers[is.layer].clip;
    if (before->name != now->name || !now->stays_put) {
        *f = (Drift){ .ticks_left = -1 };
    } else if (f->has_home) {
        f->each_tick = spot_scale(spot_sub(f->home, p->at), 1.0f / TICKS_BACK);
        f->ticks_left = TICKS_BACK - 1;
    } else {
        f->has_home = true;
        f->home = p->at;
    }
}
