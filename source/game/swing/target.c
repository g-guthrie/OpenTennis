#include "target.h"

static Quad mix_quad(Quad a, Quad b, float t)
{
    Quad q;
    for (int i = 0; i < 4; ++i) q.at[i] = spot_between(a.at[i], b.at[i], t);
    return q;
}

static Targets mix_targets(Targets a, Targets b, float t)
{
    return (Targets){ mix_quad(a.edge, b.edge, t), spot_between(a.middle, b.middle, t) };
}

static Targets rings_at(const TargetRings *r, float quality)
{
    Quad q;
    if (quality < 0.5f)
        q = mix_quad(r->ring[0], r->ring[1], as_share(quality * 2.0f));
    else if (quality <= 1.0f)
        q = mix_quad(r->ring[1], r->ring[2], as_share((quality - 0.5f) * 2.0f));
    else
        q = mix_quad(r->ring[2], r->ring[3], as_share(quality - 1.0f));
    return (Targets){ q, r->middle };
}

static float share(float past, float range) { return past <= 0.0f ? 0.0f : at_most(past / range, 1.0f); }

bool on_left_half(Spot from) { return !signbit(from.z); }

Targets targets_from(const TargetTable *t, Spot from, bool is_left, float quality)
{
    const float side = share(fabsf(from.z) - t->middle_at, t->wide_at - t->middle_at),
                forward = share(from.x + t->back_at, t->back_at - t->net_at);
    const Targets back = rings_at(&t->back, quality), back_wide = rings_at(&t->back_wide, quality),
                  net = rings_at(&t->net, quality), net_wide = rings_at(&t->net_wide, quality);
    Targets a = mix_targets(mix_targets(back, back_wide, side), mix_targets(net, net_wide, side), forward);
    if (is_left) {
        const Quad q = a.edge;
        for (int i = 0; i < 4; ++i) {
            a.edge.at[i] = q.at[i ^ 1];
            a.edge.at[i].z = -a.edge.at[i].z;
        }
        a.middle.z = -a.middle.z;
    }
    return a;
}

Spot target_of(const Targets *t, Stick s)
{
    const float ROOT_2 = 1.4142135f;
    const Spot *q = t->edge.at;
    const float along2 = s.along * s.along, across2 = s.across * s.across, one = 1.0f / sqrtf(along2 + across2);
    if (across2 > along2) {
        const float up = (one * s.along * ROOT_2 + 1.0f) * 0.5f;
        return s.across >= 0.0f ? spot_between(q[1], q[3], up) : spot_between(q[0], q[2], up);
    }
    const float over = (one * s.across * ROOT_2 + 1.0f) * 0.5f;
    return s.along >= 0.0f ? spot_between(q[2], q[3], over) : spot_between(q[0], q[1], over);
}
