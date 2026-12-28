// The ball between two hits: it leaves the racket, both players learn at once all there is to know of its way, and it flies.
#include "player_parts.h"

static const ShotKind *kind_of(const Court *c) { return c->kind ? c->kind : &c->k.shot.kind[0]; }

// ---- what is known of its way ----

static void forgets_way(Court *c)
{
    c->way.count = 0;
    c->pieces = (Pieces){ .begin_of_all = -1 };
    for (int i = 0; i < 2; ++i) {
        forget_worths(&c->who[i].likes, 0);
        forget_worths(&c->who[i].reaches, 0);
        c->who[i].path.count = 0;
    }
}

static void foresees(Court *c, bool from_net)
{
    if (!from_net) c->foreseen = c->ball; // at the cord the shot is followed once more, from the racket on
    forecast(&c->way, c->foreseen, kind_of(c),
        from_net); // one that has just been hit is followed past the net, whatever comes of it there
    Competitor *to = &c->who[!c->hitter];
    SideFacts *f = &to->side;
    if (!from_net) {
        c->way_from = c->tick;
        f->hit_at = c->tick;
        f->ball_lift = c->ball_lift;
    }
    const Struck *shot = &c->foreseen.struck;
    // After the side was told: it goes by the lift of the ball before.
    c->ball_lift = shot->speed > 0.0f ? shot->lift : spin_of(kind_of(c), shot->from.y, shot->variation).lift;
    for (int i = 0; i < 2; ++i) {
        forget_worths(&c->who[i].likes, c->way.count);
        forget_worths(&c->who[i].reaches, c->way.count);
    }
}

static void both_know_way(Court *c)
{
    for (int i = 0; i < 2; ++i) player_new_way(&c->who[i]);
}

// When it bounces, touches the net, and is called. is_too_late: the point was decided before this ball was hit, so nothing is called.
static void knows_ticks(Court *c, bool is_too_late)
{
    if (!is_too_late) c->told_mode = c->ball.mode;
    ball_ticks(&c->ticks, &c->way, &c->ball, c->tick, is_too_late, c->serve_under_way);
    if (c->way.count) {
        c->bounces_at[0] = c->way.moment[c->way.count - 1].tick;
        c->bounces_at[1] = c->way.moment[c->way.stretch[1].last].tick;
    } // nobody meets it right then
    both_know_way(c);
}

static void finds_pieces(Court *c) // of the way that lie where somebody could be
{
    Coming way[LONGEST_WAY];
    WayInPieces w = { .way = way, .most_x = c->k.most_x, .most_z = c->k.most_z };
    for (int i = 0; i < c->way.count; ++i) way[i] = (Coming){ c->way.moment[i].at, c->way.moment[i].tick };
    for (int i = 0; i < 4; ++i) {
        w.first[i] = c->way.stretch[i].first;
        w.last[i] = c->way.stretch[i].last;
    }
    c->pieces = (Pieces){ .begin_of_all = -1 };
    if (c->way.count) reachable_pieces(&c->pieces, c->piece, LONGEST_WAY, &w);
}

static void both_judge_way(Court *c)
{
    finds_pieces(c);
    both_know_way(c);
    for (int i = 0; i < 2; ++i) judges_likes(&c->who[i]);
    for (int i = 0; i < 2; ++i) judges_reaches(&c->who[i]);
}

// ---- off the racket ----

static void sets_out(Flight *b, const Flight *planned, const ShotKept *s, int now) // on the arc that was worked out for it
{
    const Spot speed = b->speed;
    *b = *planned;
    b->speed = speed;
    Struck *is = &b->struck;
    is->from = s->from;
    is->to = s->lands;
    is->power = s->power;
    is->variation = s->variation;
    is->is_mirrored = s->is_mirrored;
    is->faster = is->lower = 0; // these are in the arc already
    b->cord = (Cord){ s->cord[0], s->cord[1], s->cord[2], s->cord[3] };
    b->mode = s->mode;
    b->arc.from = b->at = b->before = s->from;
    b->arc.to = s->lands;
    b->arc.seconds = s->seconds;
    b->land_tick = s->land_tick;
    b->net_height = s->over_net.y;
    b->struck_at = now;
    b->is_on = b->is_new = true;
}

static void other_side_answers(Court *c, Competitor *from, Competitor *to)
{
    if (!c->way.count) return;
    from->s.other_trouble = rule_trouble(ease_of_answer(to));
}

static void leaves_racket(Court *c, Competitor *p)
{
    Competitor *to = other_player(p);
    ShotKept *shot = kept_shot(p);
    const Kind kind = p->s.press.shot.kind;
    const bool is_serve = c->phase == PHASE_SERVE;
    c->hitter = p->who;
    c->kind = &c->k.shot.kind[shot->row];
    to->s.stood = own_view(to->s.place, to->is_far);

    sets_out(&c->ball, &c->plan.ball, shot, c->tick);
    forgets_way(c);
    foresees(c, false);
    both_judge_way(c);
    if (!is_serve && !c->is_decided) c->serve_under_way = false;
    const bool is_too_late = c->memory.of[c->turn].end.is;
    knows_ticks(c, is_too_late);
    if (!is_too_late) {
        c->turn = !c->turn;
        to->side.shot = kind == DROP_SHOT ? SLICE : kind;
        to->side.shot_at = c->tick;
    }
    if (is_serve) c->serve_hit_at = c->tick + 1;
    other_side_answers(c, p, to);

    ball_has_left(p);
    if (is_serve) form_counts_serve(p);
    c->numbers.rally_hits += 1.0f;
    court_hit_from(c, c->foreseen.struck.from);
    to->side.n.topspin_comes = to->side.shot == TOPSPIN ? 1.0f : 0.0f;
    p->s.signal[is_serve ? SIGNAL_SERVED : SIGNAL_SWUNG] = true;
    if (is_serve) live_struck(p->body);
    c->has_left = p->who + 1;
    c->last_hitter = p->who;
}

// A let clips the cord: from there on it is another ball.
static void passes_cord(Court *c)
{
    Competitor *to = &c->who[!c->hitter];
    const int touched_at = c->ticks.from;
    forgets_way(c);
    swing_ends(to);
    foresees(c, true);
    knows_ticks(c, false);
    c->ticks.from = touched_at;
    both_judge_way(c);
    player_looks(to);
    swing_begins(to);
}

void court_hit_from(Court *c, Spot at) { c->ball_numbers = (BallNumbers){ at.x, at.y, at.z }; }

void ball_goes_off(Court *c)
{
    const bool is_let = c->ball.mode == BALL_LET_IN || c->ball.mode == BALL_LET_OUT;
    if (is_let && c->ticks.from != NEVER && c->ticks.from == c->tick) passes_cord(c);
    for (int i = 0; i < 2; ++i) {
        const ShotKept *shot = kept_shot(&c->who[i]);
        if (shot->is && c->tick >= shot->tick) leaves_racket(c, &c->who[i]);
    }
}

void ball_flies(Court *c)
{
    if (!c->ball.is_on) return;
    ++c->ball.tick;
    flight_step(&c->ball, kind_of(c));
}
