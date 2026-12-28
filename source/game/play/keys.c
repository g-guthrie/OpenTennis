// What the keys ask for, as the game hears it.
#include "player_parts.h"

#include <string.h>

// The stick as it is told on: the first 40% of the way out is nothing, the rest 0 to 1; and both ways turned round.
typedef struct StickRead {
    float across, along, push, heading;
} StickRead;

static StickRead stick_of_pad(float right, float up)
{
    const float DEAD = 0.4f, out = hypotf(right, up);
    if (out <= DEAD) return (StickRead){ 0, 0, 0, -HALF_TURN };
    const float push = (at_most(out, 1.0f) - DEAD) / (1.0f - DEAD);
    return (StickRead){ -push * right / out, -push * up / out, push, within_half_turn(atan2f(right, up) + HALF_TURN) };
}

// Assisted movement (our own): once the other one has hit, a player about the baseline or behind it sets off by himself for the best place
// to meet the ball, whatever direction is pressed: for 0.9 seconds, or until he is there. Then the stick is his again. It aims all the
// while, and one who is asked to the net is left alone. It is told on as a push of the stick, so how he runs is decided as ever.
static void assists(Competitor *p, PadNow *pad)
{
    const float BESIDE = 70.0f, THERE = 60.0f; // cm: how far beside the ball he stands, and what is near enough
    const float FROM = 1128.0f;                // cm from the net: the baseline, less two feet. Further in he may want to volley
    const Court *c = p->court;
    const int LASTS = c->lab.is_on ? (int)c->lab.rule[ASSIST_TICKS] : 54; // ticks
    if (c->sent_by == 2 - p->who) p->assisted_until = p->s.place.x < -FROM ? c->tick + LASTS : 0;
    if (c->turn != p->who || c->is_decided) p->assisted_until = 0;
    if (!p->is_assisted || pad->to_net || c->tick >= p->assisted_until || !c->way.count || ball_goes_out(p)) return;

    const int best = p->s.run.place != -1 ? p->s.run.place : p->reaches.count ? best_moment(&p->reaches) : -1;
    if (best < 0 || best >= c->way.count) return;
    const Spot me = p->s.place, ball = own_view(c->way.moment[best].at, p->is_far);
    const Spot way = { ball.x - me.x, 0, ball.z + (ball.z < me.z ? BESIDE : -BESIDE) - me.z };
    const float far = spot_length(way);
    if (far < THERE) {
        p->assisted_until = 0;
        return;
    }
    pad->up = way.x / far;
    pad->right = -way.z / far;
}

void player_hears_pad(Competitor *p, const PadNow *now)
{
    State *s = &p->s;
    if (!p->is_human) return;
    PadNow steered = *now;
    assists(p, &steered);
    // The stick's second axis grows downwards here; at the far end both are turned once more, from the second tick there on.
    const float turn = p->stick_is_far ? -1.0f : 1.0f;
    const StickRead aims = stick_of_pad(turn * now->right, -turn * now->up),
                    runs = stick_of_pad(turn * steered.right, -turn * steered.up);
    p->stick_is_far = p->is_far;
    p->before = p->now;
    p->now = *now;
    s->pad.across = aims.across;
    s->pad.along = aims.along;
    s->pad.way = (Push){ .heading = runs.heading, .strength = runs.push };
    s->pad.to_net = now->to_net;
    s->pad.to_baseline = now->to_baseline;
    s->pad.turned_back = now->to_baseline && !p->before.to_baseline;
    s->pad.turned_to_net = now->to_net && !p->before.to_net;
    ShotButtons *b = &p->pressed;
    for (int i = 0; i < SHOT_KEYS; ++i) {
        b->down[i] = s->pad.buttons[i] = now->shot[i];
        b->pressed[i] = now->shot[i] && !p->before.shot[i];
        b->let_go[i] = !now->shot[i] && p->before.shot[i];
    }
    swing_hears_pad(p);
    serve_hears_pad(p);
}

void player_lays_pad_down(Competitor *p) { memset(&p->s.pad, 0, sizeof p->s.pad); }

void player_reads_pad(Competitor *p)
{
    State *s = &p->s;
    const int tick = p->court->tick;
    ButtonsKept *k = &p->swing.buttons;
    if (!p->is_human) return;
    read_buttons(k, &p->pressed, tick);
    s->pad.holds = k->is_asked;
    swing_reads_pad(p);
    keep_stick(&p->stick, s->steer.way.strength, s->steer.way.heading,
        tick); // not the stick itself: where he was steered in the last tick
}
