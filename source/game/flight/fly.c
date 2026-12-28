#include "fly.h"

#include "../player/bones.h"
#include "ticks.h"

static const Spot UP = { 0, 1, 0 };
static const float METRES = 0.01f;

static bool is_let(const Flight *b) { return b->mode == BALL_LET_IN || b->mode == BALL_LET_OUT; }

// ---- struck ----

static void lay_arc(Flight *b, const ShotKind *k)
{
    const Struck *s = &b->struck;
    b->arc.from = s->from;
    b->arc.to = (Spot){ s->to.x, b->ball_radius, s->to.z };
    b->arc.drag = k->drag * (1.0f + s->drags);
    b->spin = s->speed > 0.0f ? (Spin){ .lift = s->lift, .side = s->bends } : spin_of(k, s->from.y, s->variation);
    b->spin.side *= 1.0f + s->bends_more;
    b->arc.force = spin_force(b->spin, spot_sub(b->arc.from, b->arc.to), s->is_mirrored);
}

ShotFound flight_plan(Flight *b, const ShotKind *k, const ShotAsk *ask)
{
    lay_arc(b, k);
    if (b->struck.speed > 0.0f && ask->by_kind)
        return time_at_speed(&b->arc, &b->land_tick, b->struck.speed, ask->net_height + ask->ball_radius);
    return shot_time(&b->arc, &b->land_tick, k, ask);
}

static AtNet at_net(const Flight *b)
{
    switch (b->mode) {
    case BALL_NET:
    case BALL_FRAMED: return NET_STOPS;
    case BALL_LET_IN:
    case BALL_LET_OUT: return NET_HAS_CORD;
    case BALL_IN:
    case BALL_OUT: return b->arc.to.x * b->arc.from.x > 0.0f ? NET_STOPS : NET_LETS_PASS; // stays on its own side
    default: return NET_LETS_PASS;
    }
}

static void goes_on(Flight *b, Spot speed) // from where it is
{
    b->way.from = b->at;
    b->way.speed = speed;
    b->way.since = b->tick;
}

static void launch(Flight *b, const ShotKind *k)
{
    lay_arc(b, k);
    b->bounces = b->tick = 0;
    b->at_net = at_net(b);
    b->touched_net = false;
    b->at = b->before = b->arc.from;
    goes_on(b, arc_launch(&b->arc));
}

// ---- off the court and the net ----

static Spot turned_about(Spot v, Spot axis, float angle) { return turn_spot(turn_of(spot_unit(axis), angle), v); }

static void keeps_lift(Flight *b, float share, Spot way) // of its spin nothing else outlives a bounce or the cord
{
    b->spin = (Spin){ .lift = b->spin.lift * share };
    b->arc.force = spin_force(b->spin, spot_flat(way), b->struck.is_mirrored);
}

static void bounce(Flight *b, const ShotKind *k, Spot v)
{
    const float REBOUND = 5.0f, lift = b->spin.lift;
    v.y = -v.y;
    const float angle = atan2f(v.y, hypotf(v.x, v.z)); // it comes up at this one, unless its spin has a say
    const float steeper = (line_value(&k->rebound, angle) * (1.0f + b->struck.kicks) - angle) * fabsf(lift * REBOUND);
    v = spot_scale(v, (1.0f - line_value(&k->speed_lost, lift)) * (1.0f + b->struck.skids));
    v = turned_about(turned_about(v, spot_cross(v, UP), steeper), UP, line_value(&k->kick, b->spin.side) * (1.0f + b->struck.kicks_aside) + b->struck.turns);
    ++b->bounces;
    keeps_lift(b, (1.0f - line_value(&k->spin_lost, lift)) * (1.0f + b->struck.spin_stays), v);
    goes_on(b, v);
}

static void into_net(Flight *b, Spot v)
{
    const float KEEPS = 0.2f;
    ++b->bounces;
    keeps_lift(b, 0.0f, v);
    goes_on(b, (Spot){ -v.x * KEEPS, v.y * KEEPS, v.z * KEEPS });
}

static void over_cord(Flight *b, Spot v)
{
    const float TO_RADIANS = DEGREE, climbs = atan2f(fabsf(v.y), hypotf(v.x, v.z)) + b->cord.up * TO_RADIANS;
    v = turned_about(turned_about(v, spot_cross(v, UP), climbs), UP, b->cord.turn * TO_RADIANS);
    v = spot_scale(v, 1.0f - b->cord.speed_lost);
    keeps_lift(b, 1.0f - b->cord.spin_lost, v);
    goes_on(b, v);
}

static void meet_net(Flight *b)
{
    if (b->at.x * b->before.x >= 0.0f || b->at_net == NET_LETS_PASS) return;
    // A shot to its own side goes over the net unasked if it is high enough.
    if (b->arc.from.x * b->arc.to.x > 0.0f && b->at.y - b->ball_radius > b->net_height) return;
    const Spot step = spot_sub(b->at, b->before), speed = spot_scale(step, TICKS_A_SECOND);
    b->at = spot_add(b->before, spot_scale(step, b->before.x / (b->before.x - b->at.x)));
    b->at.x = 0.0f;
    b->touched_net = true;
    if (b->at_net == NET_HAS_CORD)
        over_cord(b, speed);
    else if (!b->ignores_net)
        into_net(b, speed);
}

// ---- a tick ----

void flight_step(Flight *b, const ShotKind *k)
{
    if (!b->is_on) return;
    if (b->is_new) {
        launch(b, k);
        b->is_new = false;
        return;
    }
    const bool as_planned = b->bounces == 0 && !is_let(b);
    b->before = b->at;
    b->at = arc_after(&b->arc, b->way.from, b->way.speed, (float)(b->tick - b->way.since) / TICKS_A_SECOND);
    if (as_planned && b->tick >= b->land_tick) {
        b->at = b->arc.to;
        bounce(b, k, arc_speed_after(&b->arc, b->way.speed, b->arc.seconds));
    } else if (!as_planned && b->at.y < b->ball_radius && b->at.y <= b->before.y) {
        const Spot speed = spot_scale(spot_sub(b->at, b->before), TICKS_A_SECOND);
        b->at.y = b->ball_radius;
        bounce(b, k, speed);
    }
    meet_net(b);
    b->speed = spot_scale(spot_sub(b->at, b->before), TICKS_A_SECOND * METRES);
}

// ---- over the net at a height ----

static Spot crossing(Spot from, Spot to)
{
    if (from.x == to.x) return (Spot){ 0, 0, 0 };
    return (Spot){ 0, 0, between(from.z, to.z, from.x / (from.x - to.x)) };
}

Spot net_crossing(Spot from, Spot to, const Line *net_height)
{
    Spot at = crossing(from, to);
    at.y = line_value(net_height, at.z);
    return at;
}

Spot past_net(Spot from, Spot to, float by)
{
    return spot_add(crossing(from, to), spot_scale(spot_unit(spot_flat(spot_sub(to, from))), by));
}

void flight_cross_at(Flight *b, const ShotKind *k, const ShotAsk *ask, float by)
{
    enum { TIMES = 10 };

    Spot high = b->struck.to, low = past_net(b->struck.from, b->struck.to, by);
    for (int i = 0; i < TIMES; ++i) {
        const Spot middle = b->struck.to = spot_scale(spot_add(low, high), 0.5f);
        const float height = flight_plan(b, k, ask).height_at_net;
        if (fabsf(height - ask->height) < 1.0f) break;
        if (height > ask->height)
            high = middle;
        else
            low = middle;
    }
}
