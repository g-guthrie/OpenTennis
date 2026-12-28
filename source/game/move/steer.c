#include "steer.h"

#include <float.h>

Spot circle(float angle) { return (Spot){ sinf(angle), cosf(angle), 0 }; }

Spot way_at(const ComingWay *w, float tick)
{
    if (w->count <= 1) return (Spot){ 0, 0, 0 };
    const int i = (int)tick, end = w->count - 1;
    const int from = i < end ? i : end - 1;
    return spot_between(w->at[from], w->at[from + 1], tick - (float)from);
}

Spot where_it_ends(const ComingWay *w, int ticks)
{
    Spot end = w->now, before = { 0, 0, 0 };
    const float step = 1.0f / (float)ticks;
    float share = 1.0f;
    for (int t = 1; t < ticks; ++t) {
        share -= step;
        const Spot at = way_at(w, (float)t);
        end = spot_add(spot_scale(spot_sub(at, before), share), end);
        before = at;
    }
    return end;
}

static Push push_towards(Spot way, Spot goal, const ComingWay *ahead, float *left)
{
    enum { SLOWS_IN = 30 };

    const float NEAR_ENOUGH = 30.0f;
    *left = spot_length(way);
    Spot rest = spot_sub(goal, where_it_ends(ahead, SLOWS_IN));
    rest.y = 0;
    if (spot_length(rest) <= NEAR_ENOUGH) return (Push){ 0, 0 };
    return (Push){ -atan2f(way.z, way.x), 1.0f };
}

void steer(Steer *s, SteerBy by, StickAt stick, bool is_far, Spot place, const ComingWay *way)
{
    s->left = FLT_MAX;
    if (by == STEER_TO_PLACE) {
        Spot to = spot_sub(s->goal, place);
        to.y = 0;
        s->way = push_towards(to, s->goal, way, &s->left);
    } else if (by == STEER_BY_STICK) {
        s->stick = (Spot){ stick.up, 0, -stick.right };
        const float turn = is_far ? HALF_TURN : 0.0f;
        s->way.heading = within_half_turn(atan2f(s->stick.z, s->stick.x) + turn);
        s->way.strength = within(spot_length(s->stick), 0.0f, 1.0f);
    } else if (by == STEER_STAND)
        s->way = (Push){ 0, 0 };
    s->body = s->way;
}

void keep_beside_court(Steer *s, float z, float most_z)
{
    const float FROM = 1.047f, TO = 2.0945926f, heading = within_half_turn(s->way.heading);
    const bool out = (heading < -FROM && heading > -TO && z > most_z) || (heading > FROM && heading < TO && z < -most_z);
    if (out) s->way.strength = s->body.strength = s->feet.strength = 0.0f;
}

void may_sprint(Steer *s, bool wants, float vigor)
{
    const float TIRED = 0.1f;
    s->sprints = wants && vigor >= TIRED;
    s->pace = 1.0f;
}

void turn_body_to(Steer *s, Spot goal, Spot place, bool is_far)
{
    const Spot to = spot_sub(goal, place);
    const float angle = atan2f(to.z, to.x);
    s->body.heading = within_half_turn(is_far ? HALF_TURN - angle : -angle);
}

void look_at_speed(Lately *l, int tick, Spot place)
{
    enum { FIVES = 5 };

    const float TO_SPEED = 0.6f; // cm a tick to m/s
    if (tick > 1 && tick != l->tick) {
        const Spot step = spot_scale(spot_sub(place, l->place), TO_SPEED);
        const float length = spot_length(step);
        l->speed = l->speed - l->speed_average + length;
        l->speed_average = l->speed / (l->speed_over * FIVES);
        l->way = (spot_add(spot_sub(l->way, l->way_average), step));
        l->way_average = (spot_scale(l->way, 1.0f / (l->over * FIVES)));
    }
    l->tick = tick;
    l->place = place;
}

static bool in_same_sector(const Sector *s, int count, Push a, Push b)
{
    const Spot way_a = circle(a.heading), way_b = circle(b.heading);
    for (int i = 0; i < count; ++i, ++s) {
        if (a.strength < s->least || b.strength < s->least || a.strength > s->most || b.strength > s->most) continue;
        const float low = s->low * DEGREE + s->turned * DEGREE, high = s->high * DEGREE + s->turned * DEGREE,
                    half = (high - low) * 0.5f;
        const Spot middle = circle((high + low) * 0.5f);
        if (fabsf(arc_cosine(spot_dot(way_a, middle))) < half && fabsf(arc_cosine(spot_dot(way_b, middle))) < half) return true;
    }
    return false;
}

void hold_push(Hold *h, Steer *s, const Sector *sectors, int count, int tick, int shot_tick)
{
    const float PUSHED = 0.2f, LET_GO = 0.1f;
    if (s->way.strength > PUSHED && h->since < 0 && (float)(tick - shot_tick) < h->starts_within) h->since = tick;
    if (h->since > -1 && (float)(tick - h->since) <= h->lasts &&
        (in_same_sector(sectors, count, s->way, s->held) || s->way.strength < LET_GO))
        s->held = s->way;
}
