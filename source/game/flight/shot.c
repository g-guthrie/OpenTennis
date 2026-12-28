#include "shot.h"

#include "ticks.h"

#include <math.h>

static const float SHORTEST = 0.1f, LONGEST = 5.1f; // seconds in the air

// ---- the numbers of a shot ----

static float number_at(const Number *n, const Arc *a)
{
    const float far = hypotf(a->to.x - a->from.x, a->to.z - a->from.z);
    switch (n->kind) {
    case NUMBER_TABLE: return table_value(&n->table, far, a->from.y - a->to.y);
    case NUMBER_LINE: return line_value(&n->line, far);
    case NUMBER_FIXED: return n->fixed;
    default: return 0.0f;
    }
}

static float at_height(const Number *n, float metres) { return n->kind == NUMBER_LINE ? line_value(&n->line, metres) : n->fixed; }

Spin spin_of(const ShotKind *k, float contact_height, float variation)
{
    float is[3];
    for (int i = 0; i < 3; ++i)
        is[i] = between(
            at_height(&k->spin[i][0], contact_height * 0.01f), at_height(&k->spin[i][1], contact_height * 0.01f), variation);
    return (Spin){ .lift = is[0], .push = is[1], .side = is[2] };
}

Spot spin_force(Spin s, Spot way, bool is_mirrored)
{
    const float NEWTON = 100.0f; // in kilograms and centimetres
    const Spot on = spot_unit(way), aside = spot_cross(on, (Spot){ 0, 1, 0 }), up = spot_cross(aside, on);
    const Spot lift = spot_scale(up, s.lift), side = spot_scale(aside, is_mirrored ? -s.side : s.side);
    return spot_scale(spot_add(spot_add(lift, side), spot_scale(on, s.push)), NEWTON);
}

// ---- the search for a time ----

typedef float (*Measure)(const Arc *a);

// Two times between which a measure passes the goal: halved until they meet.
static float find_time(Arc *a, Measure measure, float goal, float below, float above)
{
    enum { HALVINGS = 20 };

    for (int i = 0; i < HALVINGS; ++i) {
        a->seconds = 0.5f * (below + above);
        if (measure(a) < goal)
            below = a->seconds;
        else
            above = a->seconds;
    }
    return a->seconds = 0.5f * (below + above);
}

static float measured(Arc *a, Measure measure, float seconds)
{
    a->seconds = seconds;
    return measure(a);
}

static float slowest_time(Arc *a) { return find_time(a, arc_launch_slows, 0.0f, LONGEST, SHORTEST); }

// The longer a ball flies, up to the slowest it can go, the slower it is.
static float time_for_speed(Arc *a, float kmh, float slowest)
{
    return measured(a, arc_launch_kmh, slowest) > kmh ? slowest : find_time(a, arc_launch_kmh, kmh, slowest, SHORTEST);
}

static float time_for_top(Arc *a, float top, float slowest)
{
    return measured(a, arc_top, slowest) < top ? slowest : find_time(a, arc_top, top, SHORTEST, slowest);
}

static float time_over_net(Arc *a, float height, float from, float slowest)
{
    const float MORE = 5.0f;
    const bool is_enough = measured(a, arc_height_at_net, slowest) >= height;
    return find_time(a, arc_height_at_net, height, from, is_enough ? slowest : slowest + MORE);
}

// ---- the time ----

// What it moves towards as the strike loses power: so much later, higher or slower.
static float weak_time(Arc *a, const ShotKind *k, float strong, float slowest)
{
    const float METRES = 100.0f, by = number_at(&k->other, a);
    switch (k->other_is) {
    case GOAL_SECONDS: return strong + by;
    case GOAL_SPEED: return time_for_speed(a, measured(a, arc_launch_kmh, strong) - by, slowest);
    case GOAL_HEIGHT: return time_for_top(a, measured(a, arc_top, strong) + by * METRES, slowest);
    default: return strong;
    }
}

static void whole_ticks(Arc *a, int *land_tick)
{
    *land_tick = (int)(a->seconds * TICKS_A_SECOND + 0.001f);
    a->seconds = (float)*land_tick / TICKS_A_SECOND;
}

static void changes_pace(Arc *a, const ShotAsk *ask, float slowest) // but over the net it goes
{
    const float needed = ask->net_height + ask->ball_radius + 1.0f,
                kmh = arc_launch_kmh(a) * (1.0f + ask->faster);
    a->seconds = time_for_speed(a, kmh, at_least(slowest, a->seconds));
    if (ask->is_framed) return;
    const float over = arc_height_at_net(a);
    if (over < needed)
        time_over_net(a, needed, a->seconds, slowest);
    else if (ask->lower > 0.0f)
        find_time(a, arc_height_at_net, between(over, needed, ask->lower), SHORTEST, a->seconds);
}

ShotFound shot_time(Arc *a, int *land_tick, const ShotKind *k, const ShotAsk *ask)
{
    const float slowest = slowest_time(a), goal = ask->by_kind ? number_at(&k->goal, a) : ask->speed;
    float strong = ask->by_kind && k->goal_is == GOAL_SECONDS ? goal : time_for_speed(a, goal, slowest);
    float weak = strong;
    if (ask->by_kind) {
        const float needed = ask->net_height + ask->ball_radius + 1.0f;
        if (!ask->is_framed && measured(a, arc_height_at_net, strong) < needed)
            strong = time_over_net(a, needed, strong, slowest);
        weak = weak_time(a, k, strong, at_least(slowest, strong));
    }
    ShotFound f = { .height_at_net = measured(a, arc_height_at_net, strong) };
    a->seconds = between(strong, weak, within(1.0f - ask->power, 0.0f, 1.0f));
    if (ask->by_kind && (ask->faster != 0.0f || ask->lower != 0.0f)) changes_pace(a, ask, slowest);
    if (ask->by_kind) whole_ticks(a, land_tick);
    f.speed = arc_launch_kmh(a);
    return f;
}

ShotFound time_at_speed(Arc *a, int *land_tick, float kmh, float over_net)
{
    const float slowest = slowest_time(a), fast = time_for_speed(a, kmh, slowest);
    a->seconds = measured(a, arc_height_at_net, fast) < over_net ? time_over_net(a, over_net, fast, slowest) : fast;
    whole_ticks(a, land_tick);
    return (ShotFound){ arc_launch_kmh(a), arc_height_at_net(a) };
}

// ---- two given, the third follows ----

// The new game asks thousands of times, so it searches faster than the game did: by where a straight line between the two ends would pass the goal.
static float find_quickly(Arc *a, Measure measure, float goal, float below, float above)
{
    enum { MOST = 24 };

    const float CLOSE = 0.0002f; // seconds

    float under = measured(a, measure, below) - goal, over = measured(a, measure, above) - goal;
    if (under >= 0) return a->seconds = below;
    if (over < 0) return a->seconds = above;
    int side = 0;
    for (int i = 0; i < MOST && fabsf(above - below) > CLOSE; ++i) {
        const float t = (below * over - above * under) / (over - under), off = measured(a, measure, t) - goal;
        if (fabsf(off) < 0.01f) return t;
        if (off < 0) {
            below = t;
            under = off;
            if (side < 0) over *= 0.5f; // the other end lags behind
            side = -1;
        } else {
            above = t;
            over = off;
            if (side > 0) under *= 0.5f;
            side = 1;
        }
    }
    return a->seconds = 0.5f * (below + above);
}

static float quick_height_at_net(const Arc *a)
{
    enum { STEPS = 4 };

    const Spot speed = arc_launch(a);
    float t = a->seconds * a->from.x / (a->from.x - a->to.x);
    for (int i = 0; i < STEPS; ++i) t -= arc_after(a, a->from, speed, t).x / arc_speed_after(a, speed, t).x;
    return arc_after(a, a->from, speed, t).y - a->to.y;
}

static LaunchFound launched(Arc *a, LaunchBy by, float kmh, float height, float lift)
{
    a->force = spin_force((Spin){ .lift = lift }, spot_sub(a->from, a->to), false);
    const float slowest = find_quickly(a, arc_launch_slows, 0, LONGEST, SHORTEST);
    if (by == LAUNCH_AT_HEIGHT)
        find_quickly(a, quick_height_at_net, height, SHORTEST, slowest);
    else if (measured(a, arc_launch_kmh, slowest) <= kmh)
        find_quickly(a, arc_launch_kmh, kmh, slowest, SHORTEST);
    return (LaunchFound){ arc_launch_kmh(a), quick_height_at_net(a), lift };
}

LaunchFound launch_for(Arc *a, LaunchBy by, float kmh, float height, float lift)
{
    enum { HALVINGS = 14 };

    if (by != LAUNCH_AT_BOTH) return launched(a, by, kmh, height, lift);
    float topspin = -0.55f, slice = 0.45f; // the more topspin a ball of the same speed has, the higher it has to go
    LaunchFound f = { 0 };
    for (int i = 0; i < HALVINGS; ++i) {
        const float middle = 0.5f * (topspin + slice);
        f = launched(a, LAUNCH_AT_SPEED, kmh, height, middle);
        if (f.height > height)
            topspin = middle;
        else
            slice = middle;
    }
    return f;
}
