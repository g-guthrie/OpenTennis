#include "reachable.h"
#include "../names.h"

void reachable_pieces(Pieces *p, Coming *out, int room, const WayInPieces *w)
{
    const int *first = w->first, *last = w->last;

    enum { STEP = 8 };

    bool is_outside = false;
    *p = (Pieces){ .begin_of_all = -1 };
    for (int i = 0; i < 4; ++i) {
        p->first[i] = p->count;
        const int steps = (last[i] - first[i]) / STEP + 1, left = room - p->count;
        if (first[i] != last[i])
            for (int n = 0; n <= (steps < left ? steps : left); ++n) {
                const Coming *at =
                    &w->way[first[i] + STEP * n < last[i] ? first[i] + STEP * n : last[i]]; // the last one is always in it
                is_outside = fabsf(at->at.x) > w->most_x || fabsf(at->at.z) > w->most_z;
                if (is_outside) break;
                out[p->count++] = *at;
            }
        if (first[i] < last[i]) {
            if (p->begin_of_all < 0) p->begin_of_all = i;
            p->end_of_all = i + 1;
        }
        p->end[i] = p->count;
        if (p->count == room || is_outside) break;
    }
}

static int ticks_into_reach(const Coming *way, int count, Spot place, float reach)
{
    const float OVERHEAD = 280.0f;
    for (int i = 0; i < count; ++i) {
        Spot d = spot_sub(place, way[i].at);
        d.y = 0;
        if (spot_dot(d, d) < reach * reach && way[i].at.y < OVERHEAD) return way[i].tick - way[0].tick;
    }
    return -1;
}

bool ball_is_close(const CloseBy *c, const Chase *p)
{
    const int i = ticks_into_reach(p->way, p->count, own_view(p->place, p->is_far), c->reach);
    return i != -1 && (float)(p->way[i].tick - p->tick) < c->ticks;
}

bool is_close_by(const CloseBy *c, const Chase *p)
{
    const Spot d = spot_sub(p->goal, p->place);
    return ball_is_close(c, p) || spot_dot(d, d) < c->far * c->far;
}

static float seen_from(Spot from, Spot s)
{
    const Spot d = spot_sub(s, from);
    return within_half_turn(HALF_TURN - atan2f(d.z, d.x));
}

bool may_stop(const CloseBy *c, const Chase *p, const ComesFrom *line)
{
    const float WELL_BESIDE = 0.8f, SAME_DEPTH = 120.0f;
    if (is_close_by(c, p)) {
        const float player = seen_from(line->from, p->place);
        if (fabsf(player) <= WELL_BESIDE) return true;
        if (within_half_turn(player - line->heading) * within_half_turn(seen_from(line->from, p->goal) - line->heading) >= 0.0f)
            return true;
    }
    return fabsf(own_view(p->place, p->is_far).z - own_view(p->goal, p->is_far).z) < SAME_DEPTH;
}

bool lets_it_through(Push push, bool is_human, bool is_far, bool has_swung, int ticks_to_ball)
{
    enum { SOON = 10 };

    const float PUSHED = 0.2f, BACKWARDS = 1.5f;
    const float heading = turned_round(push.heading, is_far);
    return (!is_human || (push.strength > PUSHED && fabsf(heading) > BACKWARDS)) && !has_swung && ticks_to_ball < SOON;
}

Timing timing_at_start(Spot own, const Coming *way, const Spot *speeds, int count, int tick)
{
    const float NOT_PRESSED = -1000.0f, NOT_LET_GO = 1000.0f, TO_KMH = 3.6f;
    Timing t = { NOT_PRESSED, NOT_LET_GO, 0, 0, 0 };
    if (!count) return t;
    const bool rises = way[count - 1].at.x >= way[0].at.x;
    int i = 0; // the first place level with the player, else the last
    while (i < count - 1 && (rises ? own.x >= way[i].at.x : own.x <= way[i].at.x)) ++i;
    t.ticks_to_ball = (float)(way[i].tick - tick);
    t.beside = fabsf(way[i].at.z - own.z);
    t.speed = spot_length(speeds[i]) * TO_KMH;
    return t;
}
