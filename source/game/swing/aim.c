#include "aim.h"
#include "../move/steer.h"
#include "../player/body.h"
#include <math.h>

static const float NOTHING = 1.1920929e-07f;

void begin_aim(Aiming *a)
{
    a->sum = (Spot){ 0 };
    a->strength = a->count = 0;
}

void aim(Aiming *a, Stick c, bool is_human)
{
    const float REST = 0.01f;
    a->way = (Spot){ c.along, 0, -c.across };
    if (is_human) {
        a->count += 1;
        a->sum = spot_add(a->sum, a->way);
        a->strength = spot_length(a->sum) / a->count;
    }
    if (fabsf(a->now.along) > REST || fabsf(a->now.across) > REST) a->last = a->now;
}

bool aimed_with(Stick *out, const Aiming *a, bool serves, bool is_far)
{
    const Stick s = serves ? a->last : a->now;
    *out = is_far ? (Stick){ -s.across, -s.along } : s;
    return fabsf(s.across) > NOTHING || fabsf(s.along) > NOTHING;
}

bool passes_server(Spot server, Spot speed, float fast, float cone, float room)
{
    if (speed.x == 0 && speed.y == 0 && speed.z == 0) return false;
    const Spot side = { 0, 0, server.z > 0 ? -1.0f : 1.0f };
    return spot_dot(speed, speed) > fast * fast && room > 0 && arc_cosine(spot_dot(spot_unit(speed), side)) * 2 < cone * DEGREE;
}

static float apart2(Spot a, Spot b)
{
    const float x = a.x - b.x, z = a.z - b.z;
    return z * z + x * x;
}

static Spot edge_at(float degrees)
{
    const Spot c = circle(degrees * DEGREE);
    return (Spot){ c.y, 0, -c.x };
}

static bool is_near_net(Spot raw) { return raw.x > -700.0f; }

Spot nearest_target(Spot target, Spot from, const Reachable *r)
{
    const float NET = 75.0f, SHORT_OF_NET = -25.0f; // cm
    from = spot_flat(from);
    Spot t = spot_flat(target);
    const float far = at_least(r->farthest, r->nearest), d = apart2(t, from);
    const bool out_of_reach = d > far * far || d < r->nearest * r->nearest;
    const Spot way = spot_unit(spot_flat(spot_sub(t, from)));
    const float heading = -atan2f(way.z, way.x) / DEGREE;
    const bool too_wide = heading < r->from || heading > r->to;
    const Spot a = spot_along(from, edge_at(r->from), far), b = spot_along(from, edge_at(r->to), far);
    if (too_wide && !out_of_reach) { // as deep as it was, on the nearer edge
        const Ray across = { t, { 0, 0, 1 } }, edge_a = { from, spot_unit(spot_sub(a, from)) },
                  edge_b = { from, spot_unit(spot_sub(b, from)) };
        Spot at_a, at_b;
        float x, y;
        rays_cross(&edge_a, &across, &at_a, &x, &y);
        rays_cross(&edge_b, &across, &at_b, &x, &y);
        t = apart2(at_a, t) < apart2(at_b, t) ? at_a : at_b;
    } else if (too_wide)
        t = apart2(a, t) < apart2(b, t) ? a : b;
    else if (out_of_reach)
        t = spot_along(from, way, far);
    if (t.x < NET && t.x > 0) t.x = SHORT_OF_NET;
    return t;
}

static void pass_wider(Spot *target, Spot from, Spot other, bool at_net, const float keeps_off[2])
{
    const float WIDE = 415.5f; // cm from the middle to the side line, and a little
    if (is_near_net((Spot){ -other.x, other.y, -other.z }) != at_net) return;
    const float own = fabsf(from.x), both = fabsf(target->x) + own;
    if (both <= 0) return;
    const Spot at_him = spot_along(from, spot_sub(*target, from), (other.x + own) / both);
    if (target->z < 0 ? at_him.z >= other.z : other.z >= at_him.z) return; // it passes on his other side
    const float room = fabsf(at_him.z - other.z), wanted = keeps_off[at_net];
    if (room >= wanted || room == 0) return;
    const Ray past = { spot_flat(from), spot_unit(spot_sub(spot_flat(other), spot_flat(from))) },
              across = { spot_flat(*target), { 0, 0, 1 } };
    Spot at;
    float x, y;
    rays_cross(&past, &across, &at, &x, &y);
    const float beside = fabsf(at.z - target->z), left = WIDE - fabsf(target->z);
    const float wider = at_most((wanted - room) / room * beside, left);
    const float most = at_net ? 300.0f : 200.0f, more = within(wider, -most, most);
    target->z = (target->z < 0 ? -more : more) + target->z;
}

void aim_past(Spot *target, Spot from, Spot opponent, const float room[2])
{
    pass_wider(target, from, opponent, true, room);
    pass_wider(target, from, opponent, false, room);
}
