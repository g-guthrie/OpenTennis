#include "player_parts.h"
#include "../rules/computer.h"

#include <string.h>

// Before the first ball of a match.
static State fresh_state(void)
{
    return (State){
        .steered = STEER_STAND,
        .other_place = { 1400.0f, 0, 0 },
        .run.own_pace = 8.0f,
        .legs.liveliness = 1.0f,
        .legs.vigor = 1.0f,
        .run.hold = { .since = -1, .starts_within = 30.0f, .lasts = 20.0f },
        .run.place = -1,
        .run.last_place = -1,
        .run.picked = -1,
        .run.began = -1,
        .meets.side = WORD_FOREHAND,
        .zone = WORD_BASELINE,
        .wait.before_hit = NAME_NO,
        .meets.looks_good = WORD_GOOD,
        .meets.looks_begun = WORD_GOOD,
        .press.let_go_after = 1000.0f,
        .run.keeps_pace = true,
        .meets.may_ground = true,
        .shot.power_most = 1.0f,
        .aim.most = 1.0f,
        .ball.ticks_after_bounce = 1000.0f,
        .made.beyond = 0.3f,
        .tired.vigor = 1.0f,
        .tired.recovery = 1.0f,
        .tired.ceiling = 1.0f,
    };
}

// ---- the body, asked by the parts ----

bool player_step_ended(Competitor *p)
{
    const Act *a = newest_act(&p->acts);
    return a && step_has_ended(a, live_choosing(p->body)->s.t);
}

bool player_plants(Competitor *p, const PlantWish *w, bool is_miss)
{
    body_knows(p);
    return live_plants(p->body, is_miss, w, &p->steps_until);
}

void player_gets_ready(Competitor *p)
{
    body_knows(p);
    live_wishes(p->body);
}

void player_sees_ball(Competitor *p)
{
    Court *c = p->court;
    const Pieces *q = &c->pieces;
    Instant at[LONGEST_WAY + 1];
    LivePiece piece[4];
    int n = 0;
    for (int i = 0; i < q->count; ++i)
        at[i] = (Instant){ c->piece[i].at.x, c->piece[i].at.y, c->piece[i].at.z, (float)c->piece[i].tick };
    for (int i = q->begin_of_all < 0 ? 0 : q->begin_of_all; i < q->end_of_all; ++i)
        piece[n++] = (LivePiece){ q->first[i], q->end[i] - 1 };
    const LiveBall ball = { at, piece, n, { c->bounces_at[0], c->bounces_at[1] }, p->is_far,
        q->begin_of_all > 0 && (q->begin_of_all & 1) };
    live_new_ball(p->body, &ball);
}

void player_foresees(Competitor *p, Zone z)
{
    p->swing.zone = z;
    live_will_stand(p->body, z.wide, z.far_back, z.at_net, z.not_at_net);
}

void player_sees_end(Competitor *p)
{
    player_foresees(p, p->swing.zone);
    player_reacts(p, false);
}

// ---- the hit ----

void player_strikes(Competitor *p)
{
    Court *c = p->court;
    p->strikes.lines = lines_for(c->phase != PHASE_SERVE ? LINES_SINGLES
            : c->to_left_court                           ? LINES_SECOND_COURT
                                                         : LINES_FIRST_COURT,
        c->ball.ball_radius);
    live_racket_fan(p->body, &p->strikes.from, &p->strikes.to);
    strike(p);
    c->ball.is_on = c->plan.ball.is_on && !is_server(p); // a serve is let go by the toss
    live_spends_swing(p->body);
}

// ---- a tick ----

void player_steers(Competitor *p)
{
    player_looks(p);
    steer_by_state(p);
}

void player_moves_body(Competitor *p)
{
    p->keeps_way = false;
    Court *c = p->court;
    State *s = &p->s;
    const BallMeeting *b = meeting(p);
    live_expects(p->body, b->is, b->at, b->tick);
    live_may_frame(p->body, p->swing.is_off);
    live_bends_way(p->body);
    if (live_was_lowered(p->body)) swing_overreaches(p);
    p->fresh = s->legs.liveliness;
    live_pace(p->body, (Pace){ p->fresh, p->wait.breath, p->rush * p->footing, p->wait.legs * p->footing });
    live_twists(p->body, p->acts.ease);
    const unsigned of = live_plays_of(p->body);
    if (of) p->plays_of = of;
    live_play(p->body);
    Spot at = live_place(p->body);
    if (newest_act(&p->acts)) {
        const Fence f = { area_of_act(p)->outer, CORNERS, c->serve_under_way && c->to_left_court };
        keep_inside(&f, &at);
        live_put(p->body, at.x, at.z);
    }
    s->place = at;
    // What the clip that plays is good for, as everybody sees it during the next tick.
    for (int i = 0; i < CLIP_FACTS; ++i)
        p->mark[i] = live_has_tag(p->body, clip_tag((ClipIs)i).group, clip_tag((ClipIs)i).name) ? 1.0f : 0.0f;
    p->wait.may_split = live_has_tag(p->body, NAME_PROPERTIES, NAME_SPLIT_STEPS_COMPLIANT);
}

// ---- the start of a match, and of a point ----

void player_plays_as(Competitor *p, const PlayerWho *is, bool has_talents)
{
    State *s = &p->s;
    p->plays_as = is;
    s->rating.serve = is->serve;
    s->rating.receiving = is->receiving;
    s->rating.forehand = is->forehand;
    s->rating.backhand = is->backhand_skill;
    s->rating.volley = is->volley;
    s->rating.power = is->power;
    s->rating.speed = is->speed;
    for (int i = 0; i < 3; ++i) p->talents[i] = (Talent){ is->talent[i], has_talents ? 1.0f : 0.0f };
    for (int i = 0; i < TALENTS_KNOWN; ++i) {
        p->skill[i] = 0.0f;
        for (int j = 0; j < 3; ++j)
            if (has_talents && talent_name((HasTalent)i) == is->talent[j]) p->skill[i] = 1.0f;
    }
}

void open_player(Competitor *p, Court *c, const Rules *k, int who, const PlayerWho *is, LiveStage *stage)
{
    State *s = &p->s;
    p->court = c;
    p->k = k;
    p->who = who;
    p->is = is;
    p->is_far = p->stick_is_far = who == 0;
    p->footing = 1.0f;
    p->wait.breath = p->wait.legs = 1.0f; // the stick is meant for the end where x is above 0: there the original's camera stands
    p->body = live_open(stage, (LiveWho){ is->is_left, is->is_woman, is->height });
    *s = fresh_state();
    p->brain.style = find_style(is->computer_style);
    player_plays_as(p, is, true);
    p->lately = (Lately){ .over = 0.6f, .speed_over = 0.6f };
    s->side.plays_left = is->is_left;
    s->swing.style = is->style;
    Competitor *other = &c->who[!who];
    p->among = (Among){ s, &other->s, &p->brain, &c->numbers, &c->ball_numbers, &p->side.n, p->skill, p->mark };
    p->build = live_build(p->body);
    static const Kind SHOTS_ASKED[SHOT_KEYS] = { SLICE, TOPSPIN, FLAT, LOB, DROP_SHOT };
    p->swing.shots = SHOT_KEYS;
    for (int i = 0; i < SHOT_KEYS; ++i) p->swing.shot[i].kind = SHOTS_ASKED[i];
    p->line = (Ray){ { 0 }, { p->is_far ? -1.0f : 1.0f, 0, 0 } };
    p->likes.worth = p->like;
    p->reaches.worth = p->reach;
    p->stick.count = STICK_KEPT;
    p->serve_timing = TIMING_GOOD;
    static const float START[2] = { -1260.0f, -1300.0f }, ASIDE[2] = { 150.0f, 350.0f };
    for (int i = 0; i < 2; ++i)
        for (int left = 0; left < 2; ++left) p->starts[i][left] = (Spot){ START[i], 0, left ? ASIDE[i] : -ASIDE[i] };
}

static void forgets_last_point(Competitor *p)
{
    p->footing = 1.0f;
    p->wrong_footed = 0.0f;
    memset(p->s.signal, 0, sizeof p->s.signal);
    p->side = (SideFacts){ .n = p->side.n, .hit_at = NEVER, .shot_at = NEVER };
    p->acts.ease = 0;
    legs_forget_point(p);
    racket_forgets_point(p);
    waits_anew(p);
    forgets_outlook(p);
}

void player_begins_point(Competitor *p)
{
    p->is_far = p->court->book.now.far == p->who;
    p->line = (Ray){ { 0 }, { p->is_far ? -1.0f : 1.0f, 0, 0 } };
    p->keeps_way = true;
    p->old_place = p->s.place;
    Court *c = p->court;
    State *s = &p->s;
    const bool serves_now = c->server == p->who;
    const Spot at = p->starts[!serves_now][c->to_left_court];
    forgets_last_point(p);
    form_begins_point(p);
    court_sees_part(p); // by where he stood after the last point
    s->place = at;
    p->lately.tick = c->tick;
    p->lately.place = at; // how he moved lately goes on from the last point
    live_restart(p->body, at.x, at.z, c->tick);
    live_expects(p->body, false, (Spot){ 0, 0, 0 }, 0);
    player_looks(p);
    body_knows(p);
    if (serves_now) live_give_ball(p->body);
    acts_begin(p);
}
