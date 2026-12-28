#include "fit.h"

#include <float.h>

enum { BALL_STEPS = 16 };

// The part of a line that is between two times.
static void cut_leg(Leg *l, float from, float to)
{
    const float lasts = l->to.tick - l->from.tick, begins = l->from.tick;
    if (lasts < 0.1f) return;
    const Instant each = times(minus(l->to, l->from), 1.0f / lasts), start = l->from;
    l->from = plus(times(each, from - begins), start);
    l->to = plus(times(each, to - begins), start);
}

static bool is_beside(float x, float z, Limits l) { return x >= l.x_high || l.x_low >= x || z >= l.z_high || l.z_low >= z; }

// Both doors are open in the same step of the feet: the two go on together, and are left and entered at the same share.
static bool match_in_step(const Leg *a, const Leg *b, const Leg *ball, Limits l, bool latest, Match *m)
{
    const Instant step = times(minus(ball->to, ball->from), 1.0f / BALL_STEPS), out_moves = minus(a->to, a->from);
    Instant at = ball->from;
    bool any = false;
    m->score = latest ? 0.0f : FLT_MAX;
    for (int i = 0; i < BALL_STEPS; ++i, at = plus(at, step)) {
        const Leg in = moved(*b, at);
        const Instant moves = minus(in.to, in.from);
        const float when = (in.from.tick - a->from.tick) / (out_moves.tick - moves.tick);
        if (when < 0.0f || when > 1.0f || isnan(when)) continue;
        const Instant there = plus(times(out_moves, when), a->from), off = minus(plus(times(moves, when), in.from), there);
        if (is_beside(off.x, off.z, l)) continue;
        any = true;
        const float score = latest ? there.tick : off.x * off.x + off.y * off.y + off.z * off.z;
        if (latest ? score >= m->score : m->score >= score) *m = (Match){ when, when, score, at.tick };
    }
    return any;
}

typedef struct Shares {
    float from, to;
} Shares;

// Between which shares of its way a value that goes from `from` to `to` is inside the limits.
static Shares inside(float from, float to, float lowest_ok, float highest_ok)
{
    const bool rises = to >= from;
    const float least = rises ? from : to, most = rises ? to : from, over = 1.0f / (most - least == 0.0f ? 1.0f : most - least);
    const float a = as_share((lowest_ok - least) * over), b = as_share((highest_ok - least) * over);
    const float in = rises ? a : 1.0f - a, out = rises ? b : 1.0f - b;
    return out >= in ? (Shares){ in, out } : (Shares){ out, in };
}

static float share_of_time(const Leg *l, float tick)
{
    const float lasts = l->to.tick - l->from.tick;
    return as_share((tick - l->from.tick) * (1.0f / (lasts == 0.0f ? 1.0f : lasts)));
}

// How near a gap that closes evenly comes to nothing, squared, and at which share of the time.
static float nearest(Instant gap, Instant closes, float *share)
{
    const float square = closes.x * closes.x + closes.z * closes.z, half = closes.x * gap.x + closes.z * gap.z,
                twice = half + half;
    const float whole = square + twice, bottom = as_share(square == 0.0f ? 0.0f : -(half * (1.0f / square)));
    const float at_bottom = bottom * (square * bottom + twice), at_ends = at_most(0.0f, whole);
    *share = at_bottom >= at_ends ? (0.0f >= whole ? 1.0f : 0.0f) : bottom;
    return at_least((gap.x * gap.x + gap.z * gap.z) + at_most(at_bottom, at_ends), 0.0f);
}

static bool match_freely(const Leg *a, const Leg *b, const Leg *ball, Limits l, bool latest, Match *m)
{
    const Instant step = times(minus(ball->to, ball->from), 1.0f / BALL_STEPS);
    Instant at = ball->from;
    float meets = 0.0f;
    bool any = false;
    m->score = latest ? 0.0f : FLT_MAX;
    for (int i = 0; i < BALL_STEPS; ++i, at = plus(at, step)) {
        // Both, for the time that they share.
        Leg out = *a, in = moved(*b, at);
        const float from = at_least(out.from.tick, in.from.tick), to = at_least(at_most(out.to.tick, in.to.tick), from);
        cut_leg(&out, from, to);
        cut_leg(&in, from, to);
        const Instant d0 = minus(in.from, out.from), d1 = minus(in.to, out.to);
        if ((d0.x >= l.x_high && d1.x >= l.x_high) || (d0.z >= l.z_high && d1.z >= l.z_high) ||
            (l.z_low >= d0.z && l.z_low >= d1.z) || (l.x_low >= d0.x && l.x_low >= d1.x))
            continue;
        const Shares x = inside(d0.x, d1.x, l.x_low, l.x_high), z = inside(d0.z, d1.z, l.z_low, l.z_high);
        const float begins = at_least(z.from, x.from), ends = at_most(z.to, x.to);
        const Instant there = point_along(out, begins), then = point_along(out, ends), moves = minus(then, there);
        float score = then.tick, share = ends; // a little before `then`: right at the end a pose may jump
        if (!latest) {
            const Instant gap = minus(point_along(in, begins), there),
                          closes = minus(minus(point_along(in, ends), point_along(in, begins)), moves);
            score = nearest(gap, closes, &share);
            any = true;
        }
        if (latest ? !(score > m->score) : m->score < score) continue;
        any = true;
        m->score = score;
        m->ball_tick = at.tick;
        meets = moves.tick * share + there.tick;
    }
    if (!any) return false;
    m->out_share = share_of_time(a, meets);
    m->in_share = share_of_time(b, meets - m->ball_tick);
    return true;
}

static float part_between(const float part[2], float share) { return between(part[0], part[1], within(share, 0.0f, 1.0f)); }

// Cuts both ways to the part of the step that they have in common; which part of each that is, comes out as well.
static bool cut_to_step(const WayOut *o, const WayIn *w, Leg *a, Leg *b, float a_part[2], float b_part[2])
{
    const CyclePart *f = &o->door->cycle[o->part], *e = &w->door->cycle[w->part];
    const float whole[2] = { f->from, f->to }, in_feet[2] = { e->at_from, e->at_to };
    float feet[2] = { f->at_from, f->at_to };
    span_mapped(whole, o->phase, feet);
    const float both[2] = { at_least(feet[0], in_feet[0]), at_most(feet[1], in_feet[1]) };
    if (both[0] > both[1] || e->from > o->phase[1]) return false;
    span_within(feet, both, a_part);
    span_within(in_feet, both, b_part);
    *a = (Leg){ point_along(*a, a_part[0]), point_along(*a, a_part[1]) };
    *b = (Leg){ point_along(*b, b_part[0]), point_along(*b, b_part[1]) };
    return true;
}

bool ways_fit(const WayOut *o, const WayIn *w, Limits l, bool latest, Match *m)
{
    const bool in_step = o->door->has_cycle && w->door->has_cycle;
    Leg a = o->leg, b = w->leg;
    float a_part[2], b_part[2];
    if (in_step && !cut_to_step(o, w, &a, &b, a_part, b_part)) return false;
    // What the ball does in the time that leaves.
    Leg ball = { { 0, 0, 0, 0 }, minus(w->ball.to, w->ball.from) };
    const float from = at_least(a.from.tick - b.to.tick, 0.0f), to = at_most(a.to.tick - b.from.tick, ball.to.tick);
    if (to < from) return false;
    cut_leg(&ball, from, to);
    if (!in_step) return match_freely(&a, &b, &ball, l, latest, m);
    if (!match_in_step(&a, &b, &ball, l, latest, m)) return false;
    m->out_share = part_between(a_part, m->out_share);
    m->in_share = part_between(b_part, m->in_share);
    return true;
}
