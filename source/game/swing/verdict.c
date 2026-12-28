#include "verdict.h"

static const float NET_ROOM = 75.0f; // no target is nearer to the net than this

Verdict how_far_out(Spot t, const Lines *l, const OutRoom *r)
{
    const float a = r->near_lines, b = r->far_lines + a;
    if (t.x < l->x_most + a && t.z < l->z_most + a && t.x > -r->near_net && t.z > l->z_least - a) return SHOT_OUT;
    if (t.x < b + l->x_most && t.z < b + l->z_most && t.x > -r->far_net - r->near_net && t.z > l->z_least - b)
        return SHOT_OUT_FAR;
    return SHOT_OUT_WILD;
}

static Spot inside(Spot s, float x_least, const Lines *l)
{
    s.x = within(s.x, x_least, l->x_most);
    s.z = within(s.z, l->z_least, l->z_most);
    return s;
}

bool is_past_lines(Spot t, const Lines *l)
{
    const float x = (t.x < 0.0f ? -t.x : t.x) - l->x_most, z = t.z < 0.0f ? l->z_least - t.z : t.z - l->z_most;
    return x > 0.0f || z > 0.0f || t.x < 0.0f;
}

static float square(float x, float z) { return x * x + z * z; }

// The hitter cannot put the ball out there: over the nearest line instead, as long as one is near.
static bool over_nearest_line(Spot *t, const Lines *l, Random *dice)
{
    const float NEAR = 40000.0f, MOST = 200.0f; // NEAR: 200 cm, squared
    const Spot low = { t->x, 0, l->z_least }, high = { t->x, 0, l->z_most }, back = { l->x_most, 0, t->z };
    const float to_low = square(low.x - t->x, low.z - t->z), to_high = square(high.x - t->x, high.z - t->z),
                to_back = square(back.x - t->x, back.z - t->z);
    float way = -1.0f;
    Spot at = *t;
    if (to_low < to_high && to_low < to_back) {
        way = to_low;
        at = low;
    }
    if (to_high < to_low && to_high < to_back) {
        way = to_high;
        at = high;
    }
    if (to_back < to_high && to_back < to_low) {
        way = to_back;
        at = back;
    }
    if (way > NEAR) return false;
    const float by = random_between(dice, sqrtf(way), MOST);
    *t = put_out(spot_add(spot_scale(spot_unit(spot_sub(at, *t)), by), *t), l);
    return true;
}

Verdict roll_verdict(Spot target, const Shooter *by, const Chances *c, const Lines *l, const Fan *f, Random *dice)
{
    const float misses = random_between(dice, 0.0f, 1.0f), nets = random_between(dice, 0.0f, 1.0f),
                clips = random_between(dice, 0.0f, 1.0f);
    const OutRule can = out_rule(f, by->from, by->is_far, by->is_serve, l);
    const bool let = c->can_hit_net && clips < c->let, miss = misses < c->out;
    if (!let && miss && nets < c->net && c->can_hit_net) return SHOT_NET;
    if (!can.may_stay_in || (!let && can.may_go_out && miss) || is_past_lines(target, l)) return SHOT_OUT;
    return let ? SHOT_LET : SHOT_IN;
}

Spot put_in(Spot target, const Lines *l) { return inside(target, NET_ROOM, l); }

Verdict keep_out(Spot *out, Spot aimed, const Shooter *by, const Lines *l, const Fan *f, Random *dice)
{
    const Spot there = by->is_far ? (Spot){ -out->x, out->y, -out->z } : *out;
    if (by->is_serve || within_fan(f, by->from, there, by->is_far)) return SHOT_OUT;
    *out = aimed;
    if (over_nearest_line(out, l, dice)) return SHOT_OUT;
    *out = inside(aimed, -l->x_most, l);
    return SHOT_IN;
}

float off_the_net(float x)
{
    if (x > 0.0f && x < NET_ROOM) return NET_ROOM;
    if (x < 0.0f && x > -NET_ROOM) return -NET_ROOM;
    return x;
}
