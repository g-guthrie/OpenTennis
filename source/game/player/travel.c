#include "travel.h"

#include "../math/spot.h"

static PathPoint path_at(const PathPoint *p, float at)
{
    const int i = (int)at;
    const float past = at - (float)i;
    return (PathPoint){ between(p[i].side, p[i + 1].side, past), between(p[i].ahead, p[i + 1].ahead, past) };
}

PathPoint travel_between(const Ground *g, int recording, float from, float to)
{
    const Recording *r = &g->recordings[recording];
    const PathPoint a = path_at(g->path + r->first, r->length * from), b = path_at(g->path + r->first, r->length * to);
    return (PathPoint){ b.side - a.side, b.ahead - a.ahead };
}

Travel travel_of_pose(const Ground *g, const Pose *pose)
{
    Travel sum = { 0.0f, 0.0f, 0.0f };
    for (int i = 0; i < pose->count; ++i) {
        const Playing *p = &pose->playing[i];
        const PathPoint way = travel_between(g, p->recording, p->to, p->from);
        const Spot turned = spot_turned((Spot){ way.side, 0.0f, way.ahead }, p->lean);
        const float share = g->size * p->share;
        sum.turn += p->share * p->lean;
        sum.side += share * turned.x;
        sum.ahead += share * turned.z;
    }
    return (Travel){ sum.side, g->mirror * sum.ahead, g->mirror * sum.turn };
}

static float step_ahead(const Ahead *a, float next, float now)
{
    const float span[2] = { next, now };
    a->who->pose->count = 0;
    return play_timeline(a->layers, a->count, a->who, a->pace, a->leans, span);
}

static void add_way(const Ahead *a, Foreseen *at)
{
    const Travel way = travel_of_pose(a->ground, a->who->pose);
    at->side += way.side;
    at->ahead += way.ahead;
}

int foresee(const Ahead *a, float now, int most, Foreseen *out, float *clocks)
{
    if (!a->count) return 0;
    const float end = a->layers[a->count - 1].end, last = end - 5.0f;
    Foreseen at = { 0.0f, 0.0f };
    int n = 0;
    float clock = at_least(now, a->layers[0].begin), next = clock + 1.0f;
    if (next > end) return 0;
    while (n < most) {
        float step = step_ahead(a, next, clock);
        add_way(a, &at);
        clocks[n] = clock + step;
        out[n++] = at;
        clock = at_most(clock + step, end);
        if (step == 0.0f) step = 1.0f;
        next = clock + step;
        if (next >= last) break;
    }
    return n;
}

float foresee_until(const Ahead *a, float now, float then, float first_step, int steps, Foreseen *out)
{
    float clock = now, step = first_step;
    int n = 0;
    do { // as fast as the clips go by themselves
        step = step_ahead(a, clock + step, clock);
        clock += step;
        ++n;
    } while (n < 256 && then >= clock);
    const float faster = (then - now) * (float)n / (float)steps / (clock - now);
    Foreseen at = { 0.0f, 0.0f };
    clock = now;
    step = first_step;
    for (int i = 0; i < steps; ++i) {
        step = step_ahead(a, clock + faster * step, clock);
        add_way(a, &at);
        out[i] = at;
        clock += faster * step;
    }
    return faster;
}
