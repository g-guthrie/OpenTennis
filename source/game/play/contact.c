#include "contact.h"

#include "../rules/rules.h"

// clang-format off: the curves are read in pairs

Trials trials_of(const Contact *c)
{
    return (Trials){ {
        [FAST] = curve(c->speed, 30,0, 85,1),
        [RUSHED] = curve(c->ticks_there_were, 24,1, 83,0),
        [CLIMBING] = curve(c->rises, 0.7,0, 5.5,1),
        [DROPPING] = curve(-c->rises, 0.7,0, 5.5,1),
        [WITH_TOPSPIN] = curve(-c->lift, 0,0, 0.32,1),
        [WITH_SLICE] = curve(c->lift, 0,0, 0.25,1),
        [EARLY] = curve(c->after_bounce, 0,1, 13,0),
        [STRETCHED] = c->stretch,
        [UNBALANCED] = c->stumbles,
        [TIRED] = curve(c->vigor, 0.15,1, 0.75,0),
    } };
}

float timing_costs(const Window *w, float ticks_off)
{
    const float off = fabsf(ticks_off), least = curve(-w->perfect, 0,0, 1,0.1); // where nobody can be perfect
    const float edge[] = { at_least(w->perfect, 0), w->very_good, w->good, w->poor, w->worst },
                costs[] = { 0.03f, 0.13f, 0.33f, 0.8f, 1 };
    if (off <= edge[0]) return at_least(least, edge[0] > 0 ? off / edge[0] * costs[0] : 0);
    for (int i = 1; i < 5; ++i)
        if (off < edge[i]) return at_least(least, mix(costs[i - 1], costs[i], (off - edge[i - 1]) / (edge[i] - edge[i - 1])));
    return 1;
}

float runs_wrong_way(Spot runs, Spot to_ball)
{
    const float FAR = 100.0f; // cm: nearer than that he has not to run
    const Spot way = spot_flat(to_ball);
    if (spot_length(way) < FAR) return 0.0f;
    return curve(-spot_dot(spot_flat(runs), spot_unit(way)), 0.8, 0, 3.5, 1);
}
