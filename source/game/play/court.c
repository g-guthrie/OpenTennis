#include "player_parts.h"

#include <stdlib.h>
#include <string.h>

// ---- the jobs of a frame ----

void court_sees_part(Competitor *p)
{
    State *s = &p->s;
    const Court *c = p->court;
    const CourtPart q = court_part(&c->k.at_net, &c->k.at_baseline, s->place);
    if (q != PART_AS_BEFORE) s->zone = q == PART_VOLLEY ? WORD_VOLLEY : WORD_BASELINE;
    s->signal[s->zone == WORD_BASELINE ? SIGNAL_AT_BASELINE : SIGNAL_IN_FRONT] = true;
}

// The one the ball comes to may set off. The one who hit it forgets what he had in mind between the two shots.
static void sees_new_ball(Court *c, int side)
{
    Competitor *p = &c->who[side], *other = other_player(p);
    const int since = c->tick - p->side.shot_at;
    if (p->side.shot_at == NEVER || since < 0 || since > 1) return;
    if (since == 0 || (!p->acts.users[MIND_RECEIVES] && !p->s.swing.has_missed)) p->s.signal[SIGNAL_NEW_BALL] = true;
    if (since == 1) return;
    waits_anew(other);
    forgets_outlook(other);
}

// ---- one tick of a player ----

static void looks_at_the_ball(Competitor *p) // on whose side it is to come down
{
    const Court *c = p->court;
    p->line = way_of_coming_ball(&c->way, c->ball.arc.from, c->ball.arc.to);
    const WayAside m = measure_way(&p->line, own_view(p->s.place, p->is_far), p->is_far);
    p->s.passes.partner_far = m.off;
    p->s.passes.beside = m.beside;
}

static void moves(Competitor *p)
{
    player_steers(p);
    look_at_speed(&p->lately, p->court->tick, p->s.place);
}

// Caught running away from the ball he has to get his weight round: for a moment, once he goes the right way, he is slower (WRONG_FOOTED).
static void finds_footing(Competitor *p)
{
    const int LASTS = 24; // ticks, the second half of them getting better
    const Court *c = p->court;
    const float fast = lab_feet(p);
    p->footing = fast;
    if (!c->lab.is_on || c->turn != p->who || !c->way.count || p->s.swing.state >= SWING_STARTED) return;
    const int best = p->s.run.place != -1 ? p->s.run.place : p->reaches.count ? best_moment(&p->reaches) : -1;
    if (best < 0 || best >= c->way.count) return;
    const Spot to_ball = spot_sub(own_view(c->way.moment[best].at, p->is_far), p->s.place), runs = p->lately.way_average;
    if (p->side.hit_at == c->tick) {                     // the other one hits
        p->wrong_footed = runs_wrong_way(runs, to_ball); // stays until the next one, for his balance
        p->turns_since = NEVER;
    }
    if (p->wrong_footed <= 0.0f) return;
    if (p->turns_since == NEVER && spot_dot(spot_flat(runs), spot_flat(to_ball)) > 0.0f) p->turns_since = c->tick;
    if (p->turns_since == NEVER) return;
    const float left = within(2.0f * (1.0f - (float)(c->tick - p->turns_since) / (float)LASTS), 0.0f, 1.0f);
    p->footing = fast * (1.0f - c->lab.rule[WRONG_FOOTED] / 100 * p->wrong_footed * left);
}

static void plays_on(Competitor *p)
{
    const Court *c = p->court;
    moves(p);
    form_tires(p);
    p->rush = rule_ease_of_run(&p->among);
    finds_footing(p);
    acts_tick(p);
    if (!p->acts.users[MIND_WAITS] && !p->acts.users[MIND_RECEIVES]) p->swing.look_order = TOLD_TO_LOOK_NOWHERE;
    court_sees_part(p);
    p->s.other_place = own_view(other_player(p)->s.place, true);
    if (c->tick == 5) p->s.signal[SIGNAL_MAY_WALK] = true;
}

static void both_play_on(Court *c)
{
    looks_at_the_ball(&c->who[c->turn]);
    for (int i = 0; i < 2; ++i) {
        Competitor *p = &c->who[i];
        swing_draws(p);
        p->s.in_volley_zone = rule_is_volley_zone(&p->among);
    }
    for (int i = 0; i < 2; ++i) sees_new_ball(c, i);
    for (int i = 0; i < 2; ++i) player_reads_pad(&c->who[i]);
    for (int i = 0; i < 2; ++i) plays_on(&c->who[i]);
}

static void both_come_to_rest(Court *c) // after a point the bodies still finish what they do
{
    for (int i = 0; i < 2; ++i) {
        moves(&c->who[i]);
        acts_tick(&c->who[i]);
    }
}

// ---- one tick of a point ----

static void serve_is_hit(Court *c) // from here on it is a rally
{
    Competitor *returner = &c->who[!c->server];
    if (returner->is_human) returner->starts[1][c->to_left_court] = returner->s.place;
    c->phase = PHASE_RALLY;
}

static void returner_may_leave_line(Court *c) // some ticks before the serve is hit
{
    const BallMeeting *serve = meeting(&c->who[c->server]);
    if (serve->is && c->tick >= serve->tick - c->k.leaves_line_before) c->who[!c->server].s.signal[SIGNAL_LEAVES_LINE] = true;
}

static void point_counts(Court *c)
{
    court_counts(c);
    for (int i = 0; i < 2; ++i) {
        Competitor *p = &c->who[i];
        player_reacts(p, false);
        p->s.signal[SIGNAL_POINT_OVER] = true;
        player_foresees(p, zone_of(place_in(&p->coming, 30), p->is->is_left));
    }
    c->phase = PHASE_OVER;
}

static void point_goes_on(Court *c, const PointEnd *end) // end: what the shot of the side whose turn it is has come to
{
    if (c->phase == PHASE_SERVE && c->tick == c->serve_hit_at) serve_is_hit(c);
    if (c->phase == PHASE_SERVE || c->phase == PHASE_RALLY) {
        const bool serves = c->phase == PHASE_SERVE;
        if (end[c->turn].is) {
            c->is_decided = true;
            c->phase = PHASE_DECIDED;
        }
        if (serves) returner_may_leave_line(c);
        if (!c->is_decided) both_play_on(c);
    }
    if (c->phase == PHASE_DECIDED) {
        if (end[c->turn].is && c->tick >= end[c->turn].stops_at) point_counts(c);
    }
    if (c->phase == PHASE_DECIDED || c->phase == PHASE_OVER) both_come_to_rest(c);
}

static bool is_served(const Court *c) { return c->serve_hit_at != TICK_UNKNOWN && c->serve_hit_at >= 0; }

static void sees_new_shot(Court *c)
{
    ball_goes_off(c);
    if (!is_served(c)) return;
    if (c->way.count)
        for (int i = 0; i < 2; ++i) judges_reaches(&c->who[i]);
    looks_out(&c->who[c->turn]);
    const bool hits_now = kept_shot(&c->who[0])->tick == c->tick || kept_shot(&c->who[1])->tick == c->tick;
    for (int i = 0; i < 2; ++i) learn_habit(&c->who[i].habit, c->who[i].s.place, (unsigned)c->tick, hits_now, c->turn == i);
}

// ---- from outside ----

Court *court_open(const CourtFiles *f, const PlayerWho *near, const PlayerWho *far, unsigned seed, char trouble[LONGEST_TROUBLE])
{
    Court *c = calloc(1, sizeof *c);
    if (!c) return NULL;
    if (!read_rules(&c->k, &f->rules, trouble) || !(c->stage = live_stage_open(f->players, seed))) {
        court_close(c);
        return NULL;
    }
    c->dice = (Random){ seed, seed * 1664525u + 1013904223u };
    const PlayerWho *is[2] = { near, far };
    for (int i = 0; i < 2; ++i) {
        open_player(&c->who[i], c, &c->k, i, is[i], c->stage);
        if (!c->who[i].body) {
            court_close(c);
            return NULL;
        }
    }
    c->first_of_match = true;
    c->winner = -1;
    c->ball.arc.mass = 0.06f;
    c->ball.arc.gravity = 981.0f;
    c->ball.ball_radius = 4.0f;
    c->plan.ball = c->ball;
    c->plan.ask = (ShotAsk){ .ball_radius = c->ball.ball_radius, .by_kind = true };
    court_fresh(c, &(CourtScore){ .games_to_win = 6, .most_sets = 3 });
    return c;
}

void court_filled(Court *c, size_t size) { live_stage_filled(c->stage, size); }

void court_close(Court *c)
{
    if (!c) return;
    for (int i = 0; i < 2; ++i) live_close(c->who[i].body);
    live_stage_close(c->stage);
    forget_all(&c->k.memory);
    free(c);
}

int court_parts(Court *c, MemoryPart *out)
{
    out[0] = (MemoryPart){ c, sizeof *c };
    int count = 1 + live_stage_parts(c->stage, out + 1);
    for (int i = 0; i < 2; ++i) count += live_parts(c->who[i].body, out + count);
    return count;
}

void court_clay(Court *c, bool is_clay) { c->is_clay = is_clay; }

// Equal: both play as the near one does.
static void sets_ratings(Court *c)
{
    const bool are_equal = c->lab.is_on && c->lab.rule[EQUAL_PLAYERS] > 0;
    for (int i = 0; i < 2; ++i) player_plays_as(&c->who[i], are_equal ? c->who[0].is : c->who[i].is, !are_equal);
}

void court_plays(Court *c, const Lab *l)
{
    c->lab = *l;
    sets_ratings(c);
}

const ShotNote *court_note(const Court *c, int who) { return &c->who[who].note; }

void court_assists(Court *c, int who, bool yes) { c->who[who].is_assisted = yes; }

void court_human(Court *c, int who, bool is_human)
{
    Competitor *p = &c->who[who];
    p->is_human = is_human;
    p->s.is_human = is_human;
    if (!is_human) player_lays_pad_down(p);
}

void court_fresh(Court *c, const CourtScore *score)
{
    c->book = open_book(score);
    for (int i = 0; i < 2; ++i) form_is_fresh(&c->who[i], score);
    c->first_of_match = true;
}

bool court_changes(Court *c, int who, const PlayerWho *is)
{
    Competitor *p = &c->who[who];
    const bool is_human = p->is_human, is_assisted = p->is_assisted;
    const CourtScore *s = &c->book.now;
    live_close(p->body);
    memset(p, 0, sizeof *p);
    open_player(p, c, &c->k, who, is, c->stage);
    if (!p->body) return false;
    sets_ratings(c);
    form_is_fresh(p, s);
    court_human(c, who, is_human);
    p->is_assisted = is_assisted;
    c->is_playing = false; // nobody finishes what the one before had begun
    return true;
}

void court_scores(Court *c, AfterPoint after, void *keeper)
{
    c->after = after;
    c->keeper = keeper;
}

void court_begins(Court *c)
{
    if (c->is_playing) sees_new_shot(c); // the tick that begins a point still opens as one of the last
    const CourtScore *score = &c->book.now;
    const int server = score->server;
    c->first_of_match = c->first_of_match && !c->is_playing;
    c->is_playing = true;
    c->tick = 0;
    c->phase = PHASE_SERVE;
    c->serve_hit_at = TICK_UNKNOWN;
    c->turn = server;
    c->ball_speed = 0;
    c->server = c->hitter = server;
    c->who[server].serves.step = 0; // clear the last toss before the server's new animation starts
    c->who[server].serves.shown = false;
    c->to_left_court = score->to_left_court;
    c->second_serve = score->second_serve;
    c->serve_under_way = true;
    c->serve_mark = c->is_decided = false;
    c->winner = -1;
    c->has_counted = false;
    c->thrill = 0; // why the last one ended stays known
    c->numbers.rally_hits = 0;
    c->ball.is_on = c->ball.is_new = false;
    c->ball.at = c->ball.speed = (Spot){ 0 };
    c->ball.mode = BALL_IN;
    c->ball.bounces = 0;
    c->ticks = (BallTicks){ NEVER, NEVER, NEVER, NEVER, NEVER, NEVER };
    for (int i = 0; i < 2; ++i) acts_end(&c->who[i]);
    live_point_begins(c->stage);
    c->memory = (PointMemory){ 0 }; // the way of the last ball stays known until the next one is hit
    for (int i = 0; i < 2; ++i) {
        player_begins_point(&c->who[i]);
    }
}

// Everything that happens in a sixtieth of a second, in its order.
void court_tick(Court *c, const CourtPad pads[2])
{
    PointEnd end[2]; // as the tick begins: what happens in it counts from the next one on
    for (int i = 0; i < 2; ++i) {
        const CourtPad *k = &pads[i];
        const PadNow n = { k->right, k->up, { k->flat, k->topspin, k->slice, k->lob, k->drop }, k->to_net, k->to_baseline };
        player_hears_pad(&c->who[i], &n);
        swing_begins_tick(&c->who[i]);
        end[i] = c->memory.of[i].end;
    }
    c->sent_by = 0;
    sees_new_shot(c);
    c->ball_speed = sqrtf(spot_dot(c->ball.speed, c->ball.speed)) * 3.6f;
    point_goes_on(c, end);
    if (is_served(c)) looks_out(&c->who[c->turn]);
    ball_flies(c);
    ++c->tick;
    for (int i = 0; i < 2; ++i) player_moves_body(&c->who[i]);
    if (c->has_left) c->landed = c->ball.struck.to;
    if ((c->ball.mode == BALL_LET_IN || c->ball.mode == BALL_LET_OUT) && c->tick - 1 == c->ticks.from)
        c->landed = c->way.count ? c->way.moment[c->way.stretch[1].last].at : c->ball.struck.to;
    if (c->has_left) {
        const Competitor *p = &c->who[c->has_left - 1];
        const Spot r = live_racket(p->body);
        c->sent_by = c->has_left;
        c->miss = spot_apart(spot_add(p->s.place, (Spot){ r.x, r.y, r.z }), own_view(c->ball.struck.from, p->is_far));
        c->has_left = 0;
    }
}

// ---- what others see of it ----

static Spot turned_so(Spot s, bool turns) { return turns ? (Spot){ -s.x, s.y, -s.z } : s; }

static void view_ball(const Court *c, CourtView *v, bool turns)
{
    const Flight *b = &c->ball;
    v->ball_speed = c->ball_speed;
    v->on_cord = b->is_on && (b->mode == BALL_NET || b->mode == BALL_LET_IN || b->mode == BALL_LET_OUT);
    v->bounces = b->is_on ? b->bounces : 0;
    v->ball = turned_so(b->at, turns);
    if (c->phase != PHASE_SERVE || b->is_on) return;
    const Competitor *p = &c->who[c->server];
    const LiveToss t = live_toss(p->body);
    v->ball = turned_so(own_view((Spot){ t.ball.x, t.ball.y, t.ball.z }, p->is_far), turns);
    v->in_hand = true;
}

static void view_player(const Court *c, int who, CourtPlayer *w)
{
    const Competitor *p = &c->who[who];
    const State *s = &p->s;
    w->body = p->body;
    w->is_far = who != 0;
    w->serves = c->phase == PHASE_SERVE && c->server == who;
    w->struck = c->sent_by == who + 1;
    w->asks = w->serves ? p->serves.shown : c->turn == who && p->swing.buttons.first != NO_KIND;
    w->aims = s->aim.is_free;
    w->lets_go = !w->serves && s->swing.drops_run;
    w->red_from = s->rally.is_on && s->rally.is_held ? c->lab.rule[RING_CLOSES] / 100 : 0.0f;
    w->charge = w->red_from ? s->rally.loaded : s->press.held;
    w->is_very_good = s->rally.is_on && s->rally.costs <= 0.13f;
    w->timing = s->timing.at;
    const Tiredness *tired = p->has_rested ? &p->rested : &s->tired;
    w->vigor = tired->vigor;
    w->stamina = stamina_bar(tired);
}

void court_view(const Court *c, CourtView *v)
{
    memset(v, 0, sizeof *v);
    v->phase = c->phase == PHASE_SERVE ? COURT_SERVES
        : c->phase == PHASE_RALLY      ? COURT_RALLIES
        : c->phase == PHASE_DECIDED    ? COURT_DECIDED
                                       : COURT_OVER;
    v->call = court_call(c);
    v->winner = is_first_fault(c) ? -1 : c->winner;
    v->hitter = c->hitter;
    v->tick = c->tick;
    v->miss = c->miss;
    const ShotKept *kept = &c->memory.of[c->hitter].shot;
    v->shot_kind = kept->kind;
    v->shot_power = kept->power;
    v->off_frame = kept->mode == BALL_FRAMED;
    v->serve_begun = c->phase == PHASE_SERVE && c->who[c->server].serves.step > 0;
    view_ball(c, v, c->who[0].is_far);
    for (int i = 0; i < 2; ++i) view_player(c, i, &v->who[i]);
}
