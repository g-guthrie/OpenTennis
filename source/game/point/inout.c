#include "inout.h"

#include <float.h>

static Spot turned(Spot s, bool is_far) { return is_far ? (Spot){ -s.x, s.y, -s.z } : s; } // as if the ball flew towards +x

static float square(float a, float b) { return a * a + b * b; }

Lines lines_for(LinesFor what, float ball_radius)
{
    enum { TO_BASELINE = 0, TO_SERVICE_LINE };

    static const float X[] = { 1194.5f, 646.0f }, SINGLES = 415.5f, CENTRE = 4.0f;
    const float reach = ball_radius * 2.0f;
    Lines l;
    switch (what) {
    case LINES_SINGLES: l = (Lines){ X[TO_BASELINE], -SINGLES, SINGLES }; break;
    case LINES_FIRST_COURT: l = (Lines){ X[TO_SERVICE_LINE], -CENTRE, SINGLES }; break;
    default: l = (Lines){ X[TO_SERVICE_LINE], -SINGLES, CENTRE }; break;
    }
    return (Lines){ l.x_most + reach, l.z_least - reach, reach + l.z_most };
}

float inside_by(Spot s, const Lines *l)
{
    const float x = l->x_most - fabsf(s.x), right = l->z_most - s.z, left = s.z - l->z_least;
    const float nearest = at_most(x, at_most(right, left));
    if (nearest >= 0.0f) return nearest;
    float past = x < 0.0f ? x : -FLT_MAX; // of the lines it is past, the one it is past by least
    if (right < 0.0f && right > past) past = right;
    if (left < 0.0f && left > past) past = left;
    return past;
}

Spot put_out(Spot s, const Lines *l)
{
    const float JUST_PAST = 3.0f;
    const float x = fabsf(s.x) - l->x_most, z = s.z < 0.0f ? l->z_least - s.z : s.z - l->z_most;
    if (x > JUST_PAST || z > JUST_PAST) return s;
    if (fabsf(x) < fabsf(z)) {
        const float out = l->x_most + JUST_PAST;
        s.x = s.x > 0.0f ? at_least(s.x, out) : at_most(s.x, -out);
    } else if (s.z > 0.0f)
        s.z = at_least(s.z, l->z_most + JUST_PAST);
    else
        s.z = at_most(s.z, l->z_least - JUST_PAST);
    return s;
}

bool within_fan(const Fan *f, Spot from, Spot to, bool is_far)
{
    from = spot_flat(turned(from, is_far));
    to = spot_flat(turned(to, is_far));
    const float most = at_least(f->distance, f->other_distance);
    const float way = square(from.x - to.x, from.z - to.z);
    const bool out_of_reach = way > most * most || way < f->distance * f->distance;
    const Spot unit = spot_unit(spot_sub(to, from));
    const float heading = -atan2f(unit.z, unit.x) / DEGREE;
    return heading >= f->from && heading <= f->to && !out_of_reach;
}

static Spot way_towards(float degrees) { return (Spot){ cosf(degrees * DEGREE), 0, sinf(degrees * DEGREE) }; }

static float side_of(Spot way, Spot to)
{
    return way.z * to.x - way.x * to.z;
} // above 0 on one side of the way, below on the other

OutRule out_rule(const Fan *f, Spot from, bool is_far, bool is_serve, const Lines *l)
{
    const float PAST_NET = 100.0f;
    if (is_serve) return (OutRule){ true, true };
    const Spot p = spot_flat(turned(from, is_far));
    const float near = f->distance, most = at_least(near, f->other_distance), near2 = near * near, most2 = most * most;
    const Spot a = way_towards(f->from), b = way_towards(f->to);
    const Spot net_right = { PAST_NET, 0, l->z_most }, net_left = { PAST_NET, 0, l->z_least },
               back_left = { l->x_most, 0, l->z_least }, back_right = { l->x_most, 0, l->z_most };
    const float to_net_right = square(p.x - net_right.x, p.z - net_right.z),
                to_net_left = square(p.z - net_left.z, p.x - net_left.x);
    const float to_back_left = square(p.z - back_left.z, p.x - back_left.x),
                to_back_right = square(p.z - back_right.z, p.x - back_right.x);

    const bool misses_court = (to_net_left > most2 && to_net_right > most2) || side_of(a, spot_sub(back_right, p)) > 0.0f ||
        side_of(b, spot_sub(back_left, p)) < 0.0f || (to_back_right < near2 && to_back_left < near2);
    const bool covers_court = to_back_right < most2 && to_back_left < most2 && to_net_right > near2 && to_net_left > near2 &&
        side_of(a, spot_sub(net_right, p)) < 0.0f && side_of(b, spot_sub(net_left, p)) > 0.0f;

    const Spot ends[5] = { spot_along(p, a, most), spot_along(p, a, near), spot_along(p, b, most), spot_along(p, b, near),
        spot_along(p, (Spot){ 1, 0, 0 }, most) };
    bool all_in = true;
    for (int i = 0; i < 5; ++i)
        all_in = all_in && ends[i].x < l->x_most && ends[i].z < l->z_most && ends[i].x > PAST_NET && ends[i].z > l->z_least;
    if (all_in) return (OutRule){ true, false };
    return (OutRule){ covers_court || !misses_court, true };
}

Spot fall_short(Spot target, Spot ball, float by, bool is_far, Ray *line)
{
    ball = turned(ball, is_far);
    const Spot way = spot_unit(spot_flat(spot_sub(target, ball)));
    *line = (Ray){ spot_flat(ball), spot_unit(spot_sub(spot_flat(target), spot_flat(ball))) };
    return spot_flat(spot_sub(target, spot_scale(way, by)));
}

static bool is_same(Spot a, Spot b) { return a.x == b.x && a.y == b.y && a.z == b.z; }

Spot keep_in_quad(Spot target, const Ray *line, const Quad *q)
{
    static const int ROUND[5] = { 0, 1, 3, 2, 0 };
    const float SIDE_BY_SIDE = 0.99999f;
    Spot at = { 0, 0, 0 };
    float along_line, along_side = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const Spot a = q->at[ROUND[i]], b = q->at[ROUND[i + 1]], edge = spot_sub(b, a), to = spot_sub(target, a);
        if (is_same(to, (Spot){ 0, 0, 0 }) || is_same(edge, (Spot){ 0, 0, 0 }) || is_same(a, b)) continue;
        if (fabsf(spot_dot(spot_unit(to), spot_unit(edge))) >= SIDE_BY_SIDE) continue;
        if (edge.z * to.x - edge.x * to.z >= 0.0f) continue; // on the inner side of this edge
        const Ray side = { spot_flat(a),
            spot_unit(spot_sub(spot_flat(b), spot_flat(a))) }; // side by side with it: goes on with what the edge before left
        rays_cross(line, &side, &at, &along_line, &along_side);
        if (along_side < 0.0f)
            at = a;
        else if (spot_length(edge) < along_side)
            at = b;
        target = spot_flat(at);
    }
    return target;
}
