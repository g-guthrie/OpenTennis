#include "body.h"

#include <stddef.h>

static Spot flipped(Spot s) { return (Spot){ -s.x, s.y, -s.z }; }

// ---- edges ----

static Spot way_of(float heading, float length) { return spot_turned((Spot){ length, 0.0f, 0.0f }, heading); }

static Ray ray_from(Spot at, float heading, float length)
{
    return (Ray){ spot_flat(at), spot_unit(spot_flat(way_of(heading, length))) };
}

bool rays_cross(const Ray *a, const Ray *b, Spot *at, float *along_a, float *along_b)
{
    const float across = a->way.x * b->way.z - a->way.z * b->way.x;
    if (across == 0.0f) {
        *at = a->from;
        return a->from.x == b->from.x && a->from.y == b->from.y && a->from.z == b->from.z;
    }
    const Spot off = spot_sub(a->from, b->from);
    *along_a = (off.z * b->way.x - off.x * b->way.z) / across;
    *along_b = (off.z * a->way.x - off.x * a->way.z) / across;
    *at = spot_along(a->from, a->way, *along_a);
    return true;
}

static bool goes_left(Spot from, Spot to)
{
    const float across = from.z * to.x - from.x * to.z;
    return across < -0.004f * spot_length(from) * spot_length(to); // not when they are in line
}

static void keep_on_side(Spot *at, Spot corner, Spot next)
{
    const Spot from = spot_flat(corner), edge = spot_unit(spot_sub(spot_flat(next), from));
    const Spot nearest = spot_along(from, edge, spot_dot(spot_sub(spot_flat(*at), from), edge));
    if (goes_left(edge, spot_sub(nearest, *at))) *at = nearest;
}

static void edge_of(const Fence *f, int i, Spot *corner, Spot *next)
{
    const Spot a = f->corner[i], b = f->corner[(i + 1) % f->count];
    *corner = f->is_mirrored ? (Spot){ b.x, b.y, -b.z } : a;
    *next = f->is_mirrored ? (Spot){ a.x, a.y, -a.z } : b;
}

void keep_inside(const Fence *f, Spot *at)
{
    for (int i = 0; i < f->count; ++i) {
        Spot corner, next;
        edge_of(f, i, &corner, &next);
        keep_on_side(at, corner, next);
    }
}

// ---- the way a player wants to go, before an edge ----

static void steer_along(Spot at, Spot corner, Spot next, float room, Steering *s)
{
    const float SLIDES_BELOW = 45.0f, TO_RADIANS = DEGREE; // flatter than this against an edge he goes along it
    if (s->speed <= 0.0f) return;
    const Ray me = ray_from(at, s->heading, s->speed);
    const Ray edge = { spot_flat(corner), spot_unit(spot_sub(spot_flat(next), spot_flat(corner))) };
    const Ray out = { me.from, { -edge.way.z, 0.0f, edge.way.x } };
    Spot unused;
    float along_edge = 0.0f, far = 0.0f;
    rays_cross(&edge, &out, &unused, &along_edge, &far);
    if (far <= -room || spot_dot(out.way, me.way) >= 0.0f) return;
    // What is left of the way when its part across the edge is taken off.
    const float with_edge = spot_dot(me.way, edge.way), most = SLIDES_BELOW * TO_RADIANS;
    const Spot soon = spot_along(me.from, me.way, s->speed), across = spot_unit(out.way);
    const Spot left = spot_sub(spot_along(soon, across, spot_dot(spot_sub(me.from, soon), across)), me.from);
    s->speed = fabsf(with_edge) > most ? at_most(spot_length(left), 1.0f) : 0.0f;
    s->heading = -atan2f(edge.way.z, edge.way.x);
    if (with_edge < 0.0f) s->heading = within_half_turn(s->heading + HALF_TURN);
}

static void only_sideways(Steering *s)
{
    const float QUARTER = QUARTER_TURN, EIGHTH = 0.7853982f, THREE_EIGHTHS = 2.3561945f;
    const float off = fabsf(s->heading);
    if (off > EIGHTH && off < THREE_EIGHTHS)
        s->heading = s->heading > 0.0f ? QUARTER : -QUARTER;
    else
        s->speed = 0.0f;
}

Steering steer_inside(const Fence *f, bool is_on_line, Spot at, Steering s)
{
    const float ROOM = 40.0f, ROOM_ON_LINE = 30.0f; // cm: how near an edge counts
    if (is_on_line && s.speed > 0.0f) only_sideways(&s);
    for (int i = 0; i < f->count; ++i) {
        Spot corner, next;
        edge_of(f, i, &corner, &next);
        steer_along(at, corner, next, is_on_line ? ROOM_ON_LINE : ROOM, &s);
    }
    return s;
}

// ---- where the head turns to ----

void look_at(const Sight *s, Spot place, Following *f)
{
    const float LOWEST = 50.0f, HIGHEST = 500.0f, EYES = 150.0f, AHEAD = 1500.0f, ASIDE = 800.0f;
    Spot at = { 0.0f, 0.0f, 0.0f };
    f->is_active = false;
    if (s->look == LOOK_AT_BALL) {
        at = s->faces_back ? flipped(s->ball) : s->ball;
        f->is_active = true;
    } else if (s->look == LOOK_AT_OTHERS) {
        at = spot_scale(spot_add(spot_add(at, s->others[0]), s->others[1]), 0.5f);
        at.y = EYES;
        if (s->faces_back) at = flipped(at);
        f->is_active = true;
    }
    f->target.x = within(at.x, place.x - AHEAD, place.x + AHEAD);
    f->target.y = within(at.y, LOWEST, HIGHEST);
    f->target.z = within(at.z, place.z - ASIDE, place.z + ASIDE);
}
