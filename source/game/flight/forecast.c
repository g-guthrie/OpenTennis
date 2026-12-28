#include "forecast.h"

static void tick_on(Flight *b, const ShotKind *k)
{
    ++b->tick;
    flight_step(b, k);
}

void flight_over_net(Flight *b, const ShotKind *k)
{
    const float WELL = 5.0f, from = b->arc.from.x;
    flight_step(b, k);
    for (int n = 1; n < LONGEST_WAY && (b->at.x * from > 0.0f || fabsf(b->at.x) < WELL); ++n) tick_on(b, k);
}

static int near_net(Flight *b, const ShotKind *k)
{
    const float NEAR = 50.0f;
    for (int n = 0; n < LONGEST_WAY; ++n) {
        tick_on(b, k);
        if (fabsf(b->at.x) < NEAR) return b->tick;
    }
    return NEVER;
}

static void while_bounces(Flight *b, const ShotKind *k, int bounces)
{
    for (int n = 0; n < LONGEST_WAY && b->bounces == bounces; ++n) tick_on(b, k);
}

static bool crosses(const Flight *b) { return b->arc.to.x * b->arc.from.x < 0.0f; }

void flight_to_bounce(Flight *b, const ShotKind *k)
{
    b->tick = b->bounces = 0;
    if (crosses(b)) flight_over_net(b, k);
    while_bounces(b, k, 0);
}

// ---- the forecast ----

static bool is_out(BallMode m) { return m == BALL_OUT || m == BALL_LET_OUT; }

static bool phase_ends(Phase p, const Flight *b) { return p == FALLING ? b->bounces == 1 : p != LAST_FALL && b->speed.y <= 0.0f; }

static void follow(Forecast *w, Flight *b, const ShotKind *k)
{
    const int since = b->struck_at;
    Phase phase = RISING;
    int first = 0;
    w->count = 0;
    while (b->bounces < 2 && w->count < LONGEST_WAY) {
        const int now = since + b->tick;
        w->moment[w->count] = (BallMoment){ b->at, b->speed, b->spin.lift, now, phase };
        if (phase_ends(phase, b)) {
            if (phase == FALLING) {
                w->bounces_at = now;
                if (is_out(b->mode)) w->out_at = now;
            }
            w->stretch[phase++] = (WayStretch){ first, w->count };
            first = w->count;
        }
        tick_on(b, k);
        ++w->count;
    }
    if (is_out(b->mode) && w->out_at == NOT_KNOWN) w->out_at = b->tick + since;
    w->dead_at = since + b->tick - 1;
    w->stretch[phase] = (WayStretch){ first, w->count - 1 };
    for (int i = 0; i < 3; ++i) {
        tick_on(b, k);
        w->beyond[i] = b->at;
    }
}

static void stays(Forecast *w, Flight *b, const ShotKind *k) // on its own side of the net
{
    b->tick = b->bounces = 0;
    while_bounces(b, k, 0);
    w->out_at = w->bounces_at = b->tick + b->struck_at;
    if (b->touched_net) {
        near_net(b, k);
        w->net_at = b->tick + b->struck_at;
    }
    while_bounces(b, k, 1);
    w->dead_at = b->tick + b->struck_at;
}

void forecast(Forecast *w, Flight ball, const ShotKind *k, bool sees_cord)
{
    Flight *b = &ball;
    if (!sees_cord && b->mode == BALL_LET_IN) b->mode = BALL_LET_IN_SEEN;
    if (!sees_cord && b->mode == BALL_LET_OUT) b->mode = BALL_LET_OUT_SEEN;
    b->ignores_net = !sees_cord;
    flight_step(b, k);
    w->count = 0;
    w->net_at = w->out_at = w->bounces_at = w->dead_at = NOT_KNOWN;
    if (b->mode == BALL_NET) w->net_at = near_net(b, k) + b->struck_at;
    b->touched_net = false;
    if (!crosses(b)) {
        stays(w, b, k);
        return;
    }
    flight_over_net(b, k);
    follow(w, b, k);
}

void ball_ticks(BallTicks *t, const Forecast *w, const Flight *b, int now, bool is_seen, bool is_serve)
{
    enum { FRAMED_CALL = 15, FRAMED_END = 25 };

    const BallMode mode = b->mode;
    const BallTicks was = *t;
    *t = (BallTicks){ NEVER, NEVER, NEVER, NEVER, NEVER, NEVER };
    if (is_seen) {
        t->called = was.called;
        t->net = was.net;
        t->let = was.let;
    }
    if (w->count) {
        t->from = w->moment[0].tick;
        t->bounces = w->moment[w->stretch[FALLING].last].tick;
        t->ends = w->moment[w->count - 1].tick;
    } else if (mode == BALL_OUT) {
        t->bounces = w->bounces_at;
        t->ends = w->dead_at;
    }
    if (mode == BALL_LET_IN || mode == BALL_LET_OUT) t->let = w->count ? w->moment[0].tick : 0;
    if (is_seen) return;
    if (mode == BALL_FRAMED) {
        t->called = t->bounces = now + FRAMED_CALL;
        t->ends = now + FRAMED_END;
    }
    if (is_out(mode)) t->called = w->out_at;
    if (mode == BALL_NET || (is_out(mode) && b->touched_net)) t->net = w->net_at;
    if (is_serve && t->let != NEVER && t->let >= 0 && t->let >= now) t->called = t->let;
}
