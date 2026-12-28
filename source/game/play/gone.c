// When the ball is as good as gone, so that there is no more swing for it.
#include "player_parts.h"

static bool is_behind(Competitor *p) // the ball has gone past him
{
    const Spot at = own_view(p->s.place, p->is_far), ball = p->court->ball.at; // both in the world
    if (at.x * ball.x < 0) return false;
    const float past = p->is_far ? ball.x - at.x : at.x - ball.x;
    return line_value(&p->k->swing.past, fabsf(mover_beside_ball(p))) <= past;
}

static bool comes_close(const Competitor *p)
{
    const float BESIDE = 200.0f, IN_FRONT = 100.0f; // cm
    return p->s.passes.partner_far < BESIDE && p->s.place.x - own_view(p->court->ball.at, p->is_far).x < IN_FRONT;
}

// Somebody who runs: he hardly pushes the stick any more, or would have to be faster than anyone is.
static bool stops_running(Competitor *p, int to_place)
{
    const float HARDLY = 0.25f;
    const SwingRules *k = &p->k->swing;
    State *s = &p->s;
    if (p->is_human) {
        s->run.counts = s->steer.way.strength < HARDLY ? s->run.counts + 1 : 0;
        if (s->run.counts >= k->slow_most) return true;
    }
    if (s->run.ticks <= k->run_most) return false;
    if (to_place <= 0) return true;
    const float distance = spot_apart(mover_goal(p), s->place);
    return k->pace_most < at_least(distance - k->reach, 0) / (float)to_place * 0.6f;
}

bool ball_has_gone(Competitor *p)
{
    enum { NOTICED = 20, OVERDUE = -20, TRIES = 10 }; // ticks

    const State *s = &p->s;
    const bool has_place = s->run.place != -1;
    const int to_place = has_place ? p->path.at[s->run.place].tick - p->court->tick : 0;
    const bool is_late = to_place < 0, is_overdue = to_place < OVERDUE;
    const bool has_noticed = p->court->tick - p->side.hit_at > NOTICED, lets_it = has_noticed && !comes_close(p);
    const bool lets_it_out = p->path.is_far_out && lets_it;
    bool gone = false;
    switch (s->run.now) {
    case RUN_TURNS:
    case RUN_BACKSTEPS: break;
    case RUN_ON: gone = true; break;
    case RUN_LOOKS_ON: gone = lets_it_out || (lets_it && !p->move.found[0].is_known && !p->move.found[1].is_known); break;
    case RUN_RESTS:
    case RUN_LOOKS:
    case RUN_ROUND:
    case RUN_STEPS:
    case RUN_SMASH:
    case RUN_CHOOSES: gone = is_late || lets_it_out; break;
    case RUN_SMASH_LAST: gone = is_overdue || lets_it_out; break;
    case RUN_FAST:
    case RUN_JOG:
    case RUN_SLOW: gone = stops_running(p, to_place) || is_overdue || (p->path.is_far_out && has_noticed); break;
    case RUN_AS_WISHED: gone = (is_late && is_behind(p)) || lets_it_out || s->swing.ticks_without > TRIES; break;
    default: gone = (is_late && is_behind(p)) || lets_it_out;
    }
    return gone && knows_ball(p);
}
