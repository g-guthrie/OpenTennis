#include "ready.h"
#include <float.h>

// ---- where the ball goes, seen from a player ----

static Spot flat(Spot p) { return spot_flat(p); }

static Ray way_of_ball(Spot from, Spot to) { return (Ray){ flat(from), spot_unit(spot_sub(flat(to), flat(from))) }; }

Ray way_of_coming_ball(const Forecast *f, Spot from, Spot to)
{
    if (!f->count) return way_of_ball(from, to);
    return way_of_ball(f->moment[f->stretch[FALLING].last].at, f->moment[f->count - 1].at);
}

// How far off the line, cm squared, on the ground.
static float square_off_line(const Ray *line, Spot at)
{
    const Spot p = flat(at);
    const float along = spot_dot(spot_sub(p, line->from), line->way);
    const Spot off = spot_sub(spot_add(spot_scale(line->way, along), line->from), p);
    return spot_dot(off, off);
}

WayAside measure_way(const Ray *line, Spot place, bool is_far)
{
    const float off_square = square_off_line(line, place);
    return (WayAside){ .off = sqrtf(off_square), .beside = passes_beside(line, place, is_far) };
}

// ---- the start of a run for the ball, and of a point ----

float ticks_until_past(const Forecast *f, float x, int now)
{
    static Coming way[LONGEST_WAY];
    if (!f->count) return -1.0f;
    for (int i = 0; i < f->count; ++i) way[i] = (Coming){ .at = f->moment[i].at, .tick = f->moment[i].tick };
    const int i = place_abreast(way, f->count, x);
    return (float)(f->moment[i < 0 ? f->count - 1 : i].tick - now);
}
