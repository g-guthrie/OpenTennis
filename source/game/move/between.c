#include "between.h"

static float angle_to(Spot d) { return within_half_turn(atan2f(d.z, d.x)); }

void ready_for_shot(Ready *r, Spot net, Spot baseline, bool hitter_is_far)
{
    r->net = own_view(net, hitter_is_far);
    r->baseline = own_view(baseline, hitter_is_far);
    r->is_chosen = true;
}

bool is_at_net(const ReadyRules *k, float x) { return x > -k->net; }

void ready_by_stick(Ready *r, const ReadyRules *k, const Steer *s, const ReadyNow *n)
{
    const float PUSHED = 0.1f;
    if (!r->is_chosen) return;
    const ReadyTo before = r->to;
    r->to = READY_AS_STEERED;
    if (s->body.strength < PUSHED || is_at_net(k, n->place.x)) return;
    const Spot way = spot_sub(r->net, own_view(n->place, n->is_far));
    const bool points =
        fabsf(within_half_turn(n->stick - angle_to(way)))<k->to_net * DEGREE, is_far_off = spot_dot(way, way)> k->arrived *
        k->arrived;
    const bool starts_alone = is_inside(&k->baseline, n->place);
    if (points && is_far_off && (starts_alone || n->hurries)) r->to = READY_AT_NET;
    if (r->to != before && r->to == READY_AT_NET && n->other_hits && (unsigned)(n->hit_tick - n->tick) < k->too_late)
        r->to = before;
}

int ready_call(Ready *r, const ReadyRules *k, float x, int tick)
{
    const int call = !is_at_net(k, x) && r->to == READY_AT_NET ? 2 : 0;
    if (r->called == call || k->between_calls + (float)r->called_at >= (float)tick) return -1;
    r->called = call;
    r->called_at = tick;
    return call;
}

float speed_to(Spot place, Spot goal, int ticks)
{
    const float TO_SPEED = 0.6f; // cm a tick to m/s
    return 1.0f / (float)ticks * spot_apart(place, goal) * TO_SPEED;
}

SteerBy ready_steer(Ready *r, Steer *s, const ReadyRules *k, const Waiting *n)
{
    if (!r->is_chosen) return n->was;
    if (r->to == READY_AS_STEERED || n->own_side_hits) return n->was;
    const Spot goal = own_view(r->to == READY_AT_NET ? r->net : r->baseline, n->is_far);
    const float dx = goal.x - n->place.x, dz = goal.z - n->place.z;
    if (!n->swings && (r->has_arrived || dz * dz + dx * dx < k->arrived * k->arrived)) {
        r->has_arrived = true;
        return STEER_STAND;
    }
    s->goal = goal;
    return STEER_TO_PLACE;
}

bool is_split_step(const Ready *r, const ReadyRules *k, const Steer *s, const SplitNow *n)
{
    const float heading = within_half_turn(s->way.heading), most = k->split_heading * DEGREE;
    const bool goes_ahead = heading < most && heading > -most;
    const bool in_time = n->hit_in > (float)k->split_first && n->hit_in < (float)k->split_last;
    float goes = angle_to(n->lately->way_average);
    if (n->is_far) goes = within_half_turn(goes + HALF_TURN);
    const float off = fabsf(within_half_turn(goes - angle_to(spot_sub(r->net, own_view(n->place, n->is_far)))));
    return n->is_allowed && goes_ahead && in_time && is_inside(&k->split, n->place) &&
        n->lately->speed_average > k->split_speed && off < k->split_way * DEGREE;
}
