#include "serve.h"

// ---- a person

// Topspin counts before slice, slice before flat.
static ServeStroke stroke_of_buttons(const ServeAsk *a)
{
    for (int i = SERVE_STROKES - 1; i >= 0; --i)
        if (a->toss[i]) return (ServeStroke)(i + 1);
    return SERVE_NONE;
}

void serve_with_keys(HumanServe *h, int first_wait, bool is_swinging)
{
    ServeAsk *a = &h->ask;
    a->hits = false;
    if (++h->waited <= first_wait) return;
    if (h->stroke != SERVE_NONE) { // the button that tossed the ball counts as pressed until it is hit
        a->toss[h->stroke - 1] = true;
        a->hits = a->hit[h->stroke - 1];
    } else if (!is_swinging)
        h->stroke = stroke_of_buttons(a);
    a->tosses = h->stroke != SERVE_NONE;
}

// ---- the computer

// 0, 1 or 2 by three weights; -1 exactly on an edge between two, and at nothing.
static int draw_of_three(Random *r, float a, float b, float c)
{
    const float ab = a + b, x = random_between(r, 0.0f, ab + c);
    if (x > 0.0f && x < a) return 0;
    if (a < x && x < ab) return 1;
    return ab < x && x < ab + c ? 2 : -1;
}

// SERVE_NONE exactly on an edge between two.
static ServeStroke draw_serve(Random *r, float slice, float topspin, float flat)
{
    static const ServeStroke OF[3] = { SERVE_SLICE, SERVE_TOPSPIN, SERVE_FLAT };
    const int n = draw_of_three(r, slice, topspin, flat);
    return n < 0 ? SERVE_NONE : OF[n];
}

// -1, 0 or 1.
static float draw_side(Random *r, float a, float b, float c)
{
    const int n = draw_of_three(r, a, b, c);
    return n == 0 ? -1.0f : n == 2 ? 1.0f : 0.0f;
}

void decide_serve(ComputerServe *c, const ServeHabit *w, Random *r)
{
    ServeAsk *a = &c->ask;
    const ServeStroke stroke = draw_serve(r, w->slice, w->topspin, w->flat);
    for (int i = 0; i < SERVE_STROKES; ++i) a->toss[i] = a->hit[i] = i + 1 == (int)stroke;
    a->stick_tosses = w->by_stick;
    a->tosses = !a->stick_tosses;
    c->comes_in = w->comes_in;
}

void aim_serve(ComputerServe *c, const ServeHabit *w, bool is_far, Random *r)
{
    const float turn = is_far ? -1.0f : 1.0f;
    c->right = turn * draw_side(r, w->left, w->centre, w->right);
    c->up = turn * draw_side(r, 0.0f, w->halfway, w->deep);
}

bool place_for_serve(Steer *s, SteerBy *by, Spot place, bool is_second_court, const ServePlaceRules *p, Random *r)
{
    r->a ^= r->a >> 15;
    r->a ^= r->a << 17;
    r->b *= 69069;
    if (!((float)(r->a ^ r->b) * 0x1p-32f < p->chance)) return false;
    const float z = random_between(r, p->least_z, p->most_z) * (is_second_court ? -1.0f : 1.0f);
    s->goal = (Spot){ place.x, place.y, -z };
    *by = STEER_TO_PLACE;
    return true;
}

// ---- the ball is struck

bool let_go(Toss *t, int now)
{
    if (t->is_let_go) return false;
    t->is_let_go = true;
    t->let_go = now;
    return true;
}

static ServeTiming name_timing(float timing)
{
    const float EXCELLENT = 0.2f, GOOD = 0.6f, off = fabsf(timing);
    if (off < EXCELLENT) return TIMING_EXCELLENT;
    if (off < GOOD) return TIMING_GOOD;
    return timing < 0.0f ? TIMING_TOO_SOON : TIMING_TOO_LATE;
}

void strike_serve(ServeStrike *s, Toss *t, int now, int ticks_to_contact, const Line *curve)
{
    if (s->is_by_stick) s->timing = 1.0f;
    if (s->is_human) {
        const bool never_let_go = let_go(t, now);
        const int since = now + ticks_to_contact - t->let_go;
        const float timing = curve ? line_value(curve, (float)since) : 1.0f;
        int held = t->let_go - t->tick;
        if (held < 0) held = 0;
        if (held > t->longest) held = t->longest;
        s->timing = timing;
        s->timing_shown = never_let_go ? 1.0f : timing;
        s->hold = within((float)held / (float)t->longest, 0.0f, 1.0f);
    }
    if (!s->is_by_stick) s->name = name_timing(s->timing);
}

ServeOrder order_serve(const ServeAsk *a, float hold)
{
    const float MEDIUM = 0.1f, POWERFUL = 0.8f;
    ServeOrder o;
    for (int i = 0; i < SERVE_STROKES; ++i) o.stroke[i] = a->toss[i];
    o.is_powerful = hold > POWERFUL;
    o.is_medium = hold >= MEDIUM && !o.is_powerful;
    o.by_button = a->tosses;
    o.by_stick = a->stick_tosses;
    o.kind = o.stroke[SERVE_SLICE - 1] ? KIND_SLICE : o.stroke[SERVE_TOPSPIN - 1] ? KIND_TOPSPIN : KIND_FLAT;
    return o;
}
