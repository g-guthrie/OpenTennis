// How a point ends: who sees it first, when play stops, what is called, and what is counted.
#include "player_parts.h"

// ---- when play stops ----

static int sooner(int a, int b) { return a >= b ? b : a; }

static int later(int a, int b) { return a >= b ? a : b; }

// Players go on for a moment with a ball that is hardly out, and stop before one that is far out comes down.
static int play_stops(const Competitor *p, int ended)
{
    const int A_MOMENT = 10; // ticks
    const Court *c = p->court;
    const int fate = c->memory.of[c->hitter].shot.fate;
    const bool is_far_out = fate == SHOT_OUT_FAR || fate == SHOT_OUT_WILD;
    if (p->s.meets.was_at_net) // his last step is still under way
        return p->steps_until >= c->ticks.bounces || is_far_out ? sooner(ended, p->steps_until) : ended;
    if (is_far_out) return sooner(ended, later(c->tick + 1, ended - c->k.early_end));
    return fate == SHOT_OUT || fate == SHOT_IN ? sooner(ended, c->tick + A_MOMENT) : ended;
}

void court_ends(Competitor *p, Ending why, int tick)
{
    Court *c = p->court;
    PointEnd *end = &c->memory.of[p->who].end;
    if (end->is) return; // only the first counts
    *end = (PointEnd){ .is = true, .why = why, .stops_at = play_stops(p, tick + 1) };
    c->winner = why == ENDS_LET ? -1 : why == ENDS_MISS ? !c->turn : c->turn;
    c->why = why;
    player_reacts(p, false);
}

// The one who is to hit judges the ball that comes.
bool court_judges(Competitor *p)
{
    const Court *c = p->court;
    const BallTicks *at = &c->ticks;
    if (c->memory.of[c->turn].end.is || c->is_decided) return true;
    if (c->turn != p->who) return false;
    if (c->tick == at->from && c->serve_under_way && c->told_mode == BALL_LET_IN) // off the net: known as soon as it flies
        court_ends(p, ENDS_LET, at->bounces);
    else if (c->tick == at->from && c->serve_under_way && c->told_mode == BALL_LET_OUT)
        court_ends(p, ENDS_FAULT, at->bounces);
    else if (c->tick == at->called)
        court_ends(p, ENDS_FAULT, c->tick);
    else if (at->ends != NEVER && at->ends >= 0 && c->tick >= at->ends)
        court_ends(p, ENDS_MISS, c->tick);
    else if (c->tick == at->net)
        court_ends(p, ENDS_IN_NET, c->tick);
    else
        return false;
    return true;
}

// ---- what is called ----

CourtCall court_call(const Court *c)
{
    if (!c->is_decided) return CALL_NONE;
    if (c->serve_under_way && (c->why == ENDS_FAULT || c->why == ENDS_IN_NET)) return CALL_FAULT;
    return c->why == ENDS_FAULT  ? CALL_OUT
        : c->why == ENDS_LET     ? CALL_LET
        : c->why == ENDS_IN_NET  ? CALL_IN_NET
        : c->winner == c->hitter ? CALL_MISSED
                                 : CALL_OUT;
}

bool is_first_fault(const Court *c)
{
    return c->serve_under_way && !c->second_serve && (c->why == ENDS_FAULT || c->why == ENDS_IN_NET);
}

// ---- what is counted ----

void court_counts(Court *c)
{
    const int winner = c->why == ENDS_LET || is_first_fault(c) ? -1 : c->winner;
    const CourtScore next = c->after(c->keeper, winner, court_call(c));
    const BookChange what = turn_page(&c->book, &next, winner);
    c->has_counted = true;
    for (int i = 0; i < 2; ++i)
        c->memory.of[i].end.is = false; // settled: a ball hit from now on goes over to the other side as in play
    for (int i = 0; i < 2; ++i) form_counts_point(&c->who[i], what);
}
