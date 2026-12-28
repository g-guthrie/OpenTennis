// What a player knows as a tick begins: of himself, of the ball, of the other one.
#include "player_parts.h"

#include <string.h>

void body_knows(Competitor *p)
{
    const State *s = &p->s;
    const PlayerWho *is = p->is;
    const Reaction *r = &p->reaction;
    Facts f = { .is = { [FACT_ATTITUDE] = !p->has_reacted ? 0
                        : r->seems_won                    ? NAME_POSITIVE
                                                          : NAME_NEGATIVE,
                    [FACT_CATEGORY] = r->wins_match ? NAME_END_OF_MATCH : (unsigned)WORD_USUAL_SORT,
                    [FACT_REACTION_STYLE] = is->reaction_style,
                    [FACT_IDLE] = p->has_reacted ? (unsigned)r->idle : WORD_BASELINE,
                    [FACT_VOLLEY_IDLE] = (unsigned)r->volley_idle,
                    [FACT_SERVE_STYLE] = is->serve_style,
                    [FACT_RETURN_STYLE] = is->return_style,
                    [FACT_BACKHAND] = is->backhand,
                    [FACT_BEHAVIOUR] = is->behaviour,
                    [FACT_SURFACE] = p->court->is_clay ? NAME_CLAY : 0,
                    [FACT_INTENSITY] = (unsigned)r->shown,
                    [FACT_OTHER_INTENSITY] = (unsigned)r->other,
                    [FACT_LAST_INTENSITY] = (unsigned)r->last,
                    [FACT_CHANGE_QUALITY] = (unsigned)s->meets.looks_good,
                    [FACT_OTHER_CHANGE_QUALITY] = (unsigned)s->meets.looks_begun,
                    [FACT_PLACE_ON_COURT] = (unsigned)s->zone,
                    [FACT_SPLIT_STEPS] = s->wait.before_hit,
                    [FACT_SERVE_AND_VOLLEY] = p->court_word,
                    [FACT_SWING_SIDE] = s->meets.side } };
    memcpy(f.on, r->gesture, sizeof f.on);
    f.on[SWITCH_LOOKS_LEFT] = s->side.plays_left;
    f.on[SWITCH_DIVES] = s->swing.may_dive;
    const SwingWish swing = { .kind = s->swing.kind,
        .backhand = is->backhand,
        .style = s->swing.style,
        .man_or_woman = is->is_woman ? (unsigned)WORD_WOMAN : (unsigned)WORD_MAN,
        .only = s->swing.clip,
        .is_clay = p->court->is_clay,
        .is_left = is->is_left,
        .beside = s->place.z,
        .edge = p->k->far_out };
    live_knows(p->body, &f, &swing);
    live_pace(p->body, (Pace){ p->fresh, p->wait.breath, p->rush * p->footing, p->wait.legs * p->footing });
}

void player_looks_ahead(Competitor *p) // from where the body is now
{
    Spot ahead[MOST_WAY_AHEAD];
    const int n = live_ahead(p->body, ahead);
    const Spot at = live_place(p->body);
    for (int i = 0; i < n; ++i) p->ahead[i] = ahead[i];
    p->coming = (ComingWay){ at, p->ahead, n };
}

void player_looks(Competitor *p)
{
    Court *c = p->court;
    const Lines lines = lines_for(LINES_SINGLES, c->ball.ball_radius);
    p->path.inside = inside_by(c->landed, &lines); // in the tick of a hit still of the ball before
    if (p->keeps_way)
        p->s.place = p->old_place; // all of the first tick of a point still sees where he was before it, and the way he was on
    else {
        p->s.place = live_place(p->body);
        player_looks_ahead(p);
    }
    p->move.places_are_old = true;
    const Competitor *other = other_player(p);
    const int best = other->reaches.count ? best_moment(&other->reaches) : -1;
    if (best >= 0) p->wait.other_meets_at = p->court->way.moment[best].tick;
}

void player_new_way(Competitor *p)
{
    Court *c = p->court;
    const Forecast *f = &c->way;
    BallPath *b = &p->path;
    const ShotKept *shot = coming_shot(p);
    b->count = f->count < LONGEST_PATH ? f->count : LONGEST_PATH;
    for (int i = 0; i < b->count; ++i) {
        const BallMoment *q = &f->moment[i];
        b->at[i] = (Coming){ q->at, q->tick };
        b->speed[i] = q->speed;
        b->bounces[i] = (int)q->phase;
    }
    b->bounce = f->stretch[1].last;
    b->end = f->beyond[0];
    b->line = (BallLine){ c->ball.arc.from, c->ball.arc.to };
    const int top = f->stretch[2].last;
    b->highest = c->told_mode != BALL_FRAMED && top < b->count ? b->at[top].at.y : 150.0f;
    b->is_let = c->told_mode == BALL_LET_IN || c->told_mode == BALL_LET_OUT;
    b->let_until = c->ticks.from;
    b->is_in = shot->fate == SHOT_IN;
    b->is_far_out = shot->fate == SHOT_OUT_FAR;
    see_path(p);
}
