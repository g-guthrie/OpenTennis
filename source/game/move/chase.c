#include "chase.h"
#include "../player/body.h"

float ticks_to_spare(Spot goal, Spot place, const ComingWay *way, int ticks_to_ball)
{
    const float SLOWNESS = 0.1f;
    const Spot to = spot_sub(goal, place);
    float nearest = spot_dot(to, to);
    int i = 1;
    for (; i < way->count; ++i) {
        const Spot rest = spot_sub(to, way->at[i]);
        const float d = spot_dot(rest, rest);
        if (nearest < d) break;
        nearest = d;
    }
    if (way->count <= 1) i = way->count;
    float ticks = (float)i;
    if (i == way->count) ticks = sqrtf(nearest) * SLOWNESS + ticks;
    return (float)ticks_to_ball - ticks;
}

bool has_strayed(Spot place, Spot chosen_from, bool is_settled)
{
    const Spot d = spot_sub(place, chosen_from);
    return spot_dot(d, d) > 36000.0f && !is_settled;
}

Push push_to(Spot goal, Spot place)
{
    const Spot d = spot_sub(goal, place);
    return (Push){ -atan2f(d.z, d.x), 1.0f };
}

float beside_line(Spot place, const BallLine *ball)
{
    const Spot from = { ball->from.x, 0, ball->from.z }, to = { ball->to.x, 0, ball->to.z };
    const Ray flight = { from, spot_unit(spot_sub(to, from)) }, sideways = { { place.x, 0, place.z }, { 0, 0, 1 } };
    Spot at;
    float along = 0, off = 0;
    rays_cross(&flight, &sideways, &at, &along, &off);
    return off;
}

bool comes_on_low_side(const Spot *goal, Spot place, bool is_far, const BallLine *ball)
{
    const float FAR_OFF = 200.0f;
    if (goal) {
        const float off = goal->z - place.z;
        if (off < -FAR_OFF) return true;
        if (off > FAR_OFF) return false;
    }
    const Spot own = own_view(place, is_far);
    return own_view((Spot){ own.x, 0, own.z + beside_line(own, ball) }, is_far).z < place.z;
}

Zone zone_of(Spot soon, bool is_turned)
{
    const float NET = -650.0f, BACK = -1500.0f, WIDE = 300.0f;
    const bool low = soon.z<-WIDE, high = soon.z> WIDE, at_net = soon.x > NET;
    return (Zone){ at_net, !at_net, soon.x < BACK, { is_turned ? high : low, is_turned ? low : high } };
}

CourtPart court_part(const Box *volley, const Box *baseline, Spot place)
{
    return !is_inside(baseline, place) ? PART_BASELINE
        : is_inside(volley, place)     ? PART_VOLLEY
                                       : PART_AS_BEFORE; // between the two boxes: whichever it was
}

float pace_to(const Dash *d, const Table *turning, const Table *pace)
{
    const Spot way = spot_sub(d->goal, d->place), turn = spot_sub(way, d->lately->way_average);
    const float lost = table_value(turning, d->lately->speed_average, fabsf(atan2f(turn.z, turn.x)));
    return table_value(pace, spot_length(way), (float)d->ticks_to_ball - lost - d->held_back);
}
