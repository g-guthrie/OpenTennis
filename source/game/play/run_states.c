// The states of a run for the ball: when each gives way to which other. What they begin with is in run_enter.c.
#include "player_parts.h"
#include "../move/chase.h"
#include <stdlib.h>

// Clips he may be in the middle of.
enum {
    IDLE = NAME_IDLE,
    IDLE_TO_IDLE = 0x230A53B8,
    JOG_FRONT = (int)0xF4D02677,
    BACKSTEPS = (int)NAME_BACKSTEPS_BACK,
    RUSH = NAME_RUSH,
    JOG = (int)NAME_JOG
};

static float heading_of(Spot d) { return atan2f(d.z, d.x); }

static Spot ball_at_place(const Competitor *p) { return own_view(p->path.at[p->s.run.place].at, p->is_far); }

static void stands(State *r) { r->steer.way.strength = r->steer.body.strength = r->steer.held.strength = 0; }

static void starts_from_here(Competitor *p)
{
    p->s.run.chosen_from = p->s.place;
    p->s.run.began = p->court->tick;
}

// ---- the first choice ----

// A person who turned the stick round since the plan began does not want this ball, when more than a full run would be needed.
static bool pushes_elsewhere(const Competitor *p)
{
    const State *s = &p->s;
    const float PUSHED = 0.25f, OTHER_WAY = 120.0f * DEGREE;
    const Push then = s->run.stick_at_plan, now = s->steer.way;
    const float least = at_most(s->side.least[0], s->side.least[1]);
    return then.strength > PUSHED && now.strength > PUSHED && fabsf(within_half_turn(now.heading - then.heading)) > OTHER_WAY &&
        s->run.own_pace < least && least < p->k->move.run[RULE_RUSH].most;
}

// By steps if they get him there, else at a jog, else at a full run.
static RunTo runs_as_he_must(Competitor *p, RunTo or_else)
{
    if (p->s.run.prefers_jog && chooses_place(p, RULE_JOG)) return picks_run(p);
    if (chooses_place(p, RULE_STEPS)) return picks_run(p);
    const bool gives_up = gives_up_volley(p, RULE_JOG),
               found = chooses_place(p, RULE_JOG); // RUN_CHOOSES goes by the places judged last
    if (gives_up) return RUN_CHOOSES;
    if (found) return picks_run(p);
    if (gives_up_volley(p, RULE_RUSH)) return RUN_CHOOSES;
    return chooses_place(p, RULE_RUSH) ? picks_run(p) : or_else;
}

static RunTo go_round(State *r)
{
    r->run.has_pace = false;
    return RUN_ROUND;
}

static RunTo first_choice(Competitor *p, RunTo state)
{
    State *s = &p->s;
    const float BEHIND = 150.0f * DEGREE;
    if (!s->side.known[0] && !s->side.known[1]) return state;
    if (!means_to_run(p)) return state;
    if (pushes_elsewhere(p)) {
        s->run.gave_up = true;
        return RUN_ON;
    }
    if (chooses_place(p, RULE_SMASH) || chooses_place(p, RULE_SMASH_OTHER)) return RUN_SMASH;
    if (goes_round_ball(p)) {
        if (fabsf(heading_of(spot_sub(mover_goal(p), s->place))) <= BEHIND) return go_round(s);
        s->run.has_pace = false;
        s->run.may_turn_first = true;
        return RUN_ROUND_LAST;
    }
    if (s->meets.beside != BESIDE_NOT) {
        chooses_place(p, RULE_RUSH);
        return RUN_AS_WISHED;
    }
    if (gives_up_volley(p, RULE_STEPS) || gives_up_far_volley(p)) return RUN_CHOOSES;

    const RunTo next = runs_as_he_must(p, state);
    if (next == RUN_FAST && p->is_human && !s->run.means_ball) { // a person has to want that
        s->run.place = -1;
        return state;
    }
    if (next != state) starts_from_here(p);
    return next;
}

// ---- a ball he does not play ----

static RunTo runs_on(State *r) // the way the stick was when the plan began
{
    r->run.held_push = r->run.stick_at_plan;
    return RUN_ON;
}

// The ball passes too far away: a player who stands lets it go; one who runs, or finds a last step to it, goes on.
static bool lets_it_pass(Competitor *p)
{
    const bool runs = (int)p->plays_of == RUSH || (int)p->plays_of == JOG;
    return !plants_a_step(p) && !runs;
}

static bool leaves_it(Competitor *p)
{
    if (!ball_is_past_reach(p)) return false;
    takes_side_of_ball(p);
    return lets_it_pass(p);
}

static RunTo leaves_or_runs_on(Competitor *p)
{
    if (ball_goes_out(p)) return RUN_LEAVES_OUT;
    return leaves_it(p) ? RUN_LEAVES : runs_on(&p->s);
}

// Lets the ball go by and says so; then waits until it is over, for one that lands well inside longer.
static RunTo leaves(Competitor *p, RunTo state)
{
    State *s = &p->s;
    const BallPath *path = &p->path;
    const float WELL_INSIDE = 50.0f;

    enum { SAYS_SO = 5, PASSES = 30 };

    if (s->run.has_let_go) {
        const int to_bounce = path->at[path->bounce].tick - p->court->tick;
        return to_bounce < (path->inside < WELL_INSIDE ? 1 : 20) && s->run.ticks > 1 ? RUN_ON : state;
    }
    if (state == RUN_LEAVES_OUT) {
        if (s->run.ticks <= SAYS_SO) return state;
        signal_side(s, SIGNAL_OUT_FORE, s->side.on_first != p->is->is_left);
    } else {
        if (!path->count) return state;
        const int i = abreast(p);
        if (path->at[i != -1 ? i : path->count - 1].tick - p->court->tick >= PASSES) return state;
        const bool lands_right = own_view(path->at[path->bounce].at, p->is_far).z < s->place.z;
        signal_side(s, SIGNAL_LEAVE_HIGH, lands_right != p->is->is_left);
    }
    s->run.has_let_go = true;
    return state;
}

// ---- looking ----

static bool passes_net_player(const Competitor *p)
{
    const Spot own = own_view(p->s.place, p->is_far);
    const float reach = p->s.run.net_reach * p->s.run.net_reach;
    for (int i = 0; i < p->path.count - 1; ++i) {
        const Spot d = spot_flat(spot_sub(own, p->path.at[i].at));
        if (spot_dot(d, d) < reach) return false;
    }
    return true;
}

// The computer's player stands still a moment after the other one has hit.
static bool is_still_held(const Competitor *p)
{
    const State *s = &p->s;
    const int tick = p->court->tick;
    const Hold *h = &s->run.hold;
    if (p->is_human) return tick <= p->side.hit_at;
    return h->since > -1 ? (float)(tick - h->since) <= h->lasts : tick - p->side.hit_at <= (int)h->starts_within;
}

static RunTo looks(Competitor *p, bool known)
{
    State *s = &p->s;
    if (known && coming_shot(p)->fate == SHOT_OUT_WILD) return runs_on(s);
    judges_rush(p);
    if (!p->is_human) tells_computer(p);
    if (known && is_near_the_net(p)) {
        works_out_net_reach(p);
        if (passes_net_player(p)) return leaves_it(p) ? RUN_LEAVES : runs_on(s);
    }
    if (s->run.picked != -1) {
        works_out_net_reach(p);
        swings_as(s, s->meets.beside == BESIDE_AT_NET);
        starts_from_here(p);
        return RUN_AS_WISHED;
    }
    const RunTo next = first_choice(p, RUN_LOOKS);
    if (next != RUN_LOOKS) return next;
    if (known && !s->side.known[0] && !s->side.known[1]) return leaves_or_runs_on(p);
    if (p->path.is_let && p->path.let_until <= p->court->tick) return RUN_LOOKS_ON;
    return is_still_held(p) ? RUN_LOOKS : RUN_LOOKS_ON;
}

static RunTo looks_on(Competitor *p, bool known)
{
    judges_rush(p);
    const RunTo next = first_choice(p, RUN_LOOKS_ON);
    if (next != RUN_LOOKS_ON || !known || p->s.side.known[0] || p->s.side.known[1]) return next;
    return leaves_or_runs_on(p);
}

// ---- the last steps ----

static RunTo arrived(State *r, RunTo back_to)
{
    r->run.after = back_to;
    r->run.place_at_plan = r->run.place;
    return RUN_THERE;
}

// There in time he stands and swings; there too late he runs on.
static RunTo ends_at_place(Competitor *p, RunTo state, bool known)
{
    const Arrival is = has_arrived(p);
    if (is == THERE) return arrived(&p->s, state);
    return known && is == THERE_TOO_LATE ? RUN_ON : state;
}

static RunTo steps(Competitor *p, RunTo state, bool known)
{
    State *s = &p->s;
    if (goes_round_ball(p)) return go_round(s);
    if (state == RUN_STEPS && may_stop_there(p, CLOSE_STEPS)) {
        s->run.may_turn_first = true;
        return RUN_STEPS_LAST;
    }
    if (plants_a_swing(p)) return RUN_PLANTED;
    const RunTo next = ends_at_place(p, state, known);
    if (next == RUN_ON || (next == RUN_THERE && state == RUN_STEPS_LAST)) return next;
    sees_if_late(p);
    if (!s->run.is_too_late) chooses_place(p, RULE_STEPS);
    return state;
}

static RunTo to_smash(Competitor *p, RunTo state)
{
    goes_to_place(p);
    at_full_pace(&p->s);
    if (!may_stop_there(p, CLOSE_SMASH)) return state;
    p->s.run.may_turn_first = true;
    return RUN_SMASH_LAST;
}

static RunTo smashes(Competitor *p, bool known)
{
    if (lets_ball_through(p)) return RUN_FAST;
    const RunTo next = ends_at_place(p, RUN_SMASH_LAST, known);
    if (next != RUN_SMASH_LAST) return next;
    sees_if_late(p);
    if (!p->s.run.is_too_late && !chooses_place(p, RULE_SMASH)) chooses_place(p, RULE_SMASH_OTHER);
    at_full_pace(&p->s);
    return next;
}

static RunTo volleys(Competitor *p, bool known)
{
    const RunTo next = ends_at_place(p, RUN_VOLLEY, known);
    if (next != RUN_VOLLEY) return next;
    if (!p->s.run.is_too_late) {
        chooses_place(p, RULE_STEPS);
        takes_earlier_place(p);
    }
    sees_if_late(p);
    return next;
}

static RunTo there(Competitor *p)
{
    State *s = &p->s;
    const RunTo from = s->run.after;

    enum { ANOTHER = 10 }; // ticks

    if (s->meets.beside == BESIDE_ELSE) return RUN_THERE;
    if (from == RUN_SMASH_LAST) {
        if (lets_ball_through(p)) return RUN_FAST;
    } else if (from != RUN_ROUND_LAST && from != RUN_PLANTED && goes_round_ball(p))
        return go_round(s);
    sees_if_late(p);
    if (s->run.is_too_late || !chooses_place(p, s->run.rule)) return RUN_THERE;
    return abs(s->run.place - s->run.place_at_plan) > ANOTHER ? from : RUN_THERE;
}

static RunTo planted(Competitor *p)
{
    State *s = &p->s;

    enum { STANDS = 10 };

    if (s->run.ticks <= STANDS) return RUN_PLANTED;
    s->run.is_too_late = s->run.may_arrive = true;
    prepares_ground_stroke(p, SIGNAL_LAST_FORE);
    s->run.after = RUN_PLANTED;
    return RUN_THERE;
}

// ---- turning first ----

// He runs across the court, and the place lies to his side.
static bool runs_across(const State *r, Spot to_goal)
{
    const float PUSHED = 0.2f, ABOUT = 55.0f * DEGREE;
    const Push held = r->steer.held;
    const float side = fabsf(heading_of(to_goal));
    return held.strength >= PUSHED && fabsf(fabsf(held.heading) - QUARTER_TURN) < ABOUT && side >= HALF_TURN / 4.0f &&
        side <= 3.0f * HALF_TURN / 4.0f;
}

// Just begun, and the place is less than 2.50 m away: the run may have to end or to turn first.
static RunTo turn_first(Competitor *p, RunTo state)
{
    State *s = &p->s;
    const float NEAR = 250.0f;
    if (s->run.place == -1) return state;
    const Spot goal = mover_goal(p), to_goal = spot_sub(goal, s->place);
    if (spot_length(to_goal) >= NEAR) return state;

    const Spot swing = spot_flat(spot_sub(ball_at_place(p), goal)), run = spot_sub(place_in(&p->coming, 20), s->place);
    const bool runs_at_ball = spot_dot(swing, to_goal) > 0.0f && spot_dot(run, swing) > 0.0f;
    const bool stops_short = spot_dot(to_goal, spot_sub(goal, where_it_ends(&p->coming, 20))) > 0.0f;
    const bool is_idle = (int)p->plays_of == IDLE || (int)p->plays_of == IDLE_TO_IDLE;
    const int clip = clip_of_body(p);

    RunTo first = state;
    if (runs_at_ball && !is_idle && (stops_short || runs_across(s, to_goal)))
        first = stops_short ? RUN_BACKSTEPS : RUN_TURNS;
    else if (clip == JOG_FRONT || clip == BACKSTEPS)
        first = RUN_BACKSTEPS;
    if (first != state) s->run.after = state;
    return first;
}

// Runs past the ball's line, and turns when he is 30 cm behind it.
static bool is_past_line(const Competitor *p)
{
    const float BEHIND = 30.0f;
    const Spot from = spot_flat(p->s.place), to = spot_flat(mover_goal(p)), soon = spot_flat(place_in(&p->coming, 40));
    const Ray run = { from, spot_unit(spot_sub(soon, from)) }, ball = { to, spot_unit(own_view(p->line.way, p->is_far)) };
    Spot cross = to;
    float along_run, along_ball;
    rays_cross(&run, &ball, &cross, &along_run, &along_ball);
    return spot_dot(spot_sub(cross, from), run.way) < -BEHIND;
}

static RunTo turns(Competitor *p)
{
    State *s = &p->s;
    RunTo next = RUN_TURNS;

    enum { TURN_TICKS = 10 };

    if (s->run.turns) {
        if (s->run.ticks_to_turn-- <= 0) {
            s->run.has_pace = false;
            return s->run.after;
        }
    } else if (is_past_line(p)) {
        s->run.turns = true;
        s->run.ticks_to_turn = TURN_TICKS;
        s->steer.held.heading = within_half_turn(s->steer.held.heading + HALF_TURN) >= 0.0f ? QUARTER_TURN : -QUARTER_TURN;
        begin_run_state(p, s->run.after);
    } else if (picks_ball_beside(p, BESIDE_ELSE))
        next = RUN_AS_WISHED;
    s->steer.way = s->steer.body = s->steer.held;
    return next;
}

static RunTo steps_back(State *r, bool clip_plays)
{
    if (r->run.ticks <= 3 || clip_plays) return RUN_BACKSTEPS;
    r->run.has_pace = false;
    return r->run.after;
}

// ---- to the place that was picked at once, and choosing again ----

static RunTo as_wished(Competitor *p, bool known)
{
    State *s = &p->s;

    enum { SOON = 10 };

    stands(s);
    if (s->meets.beside == BESIDE_AT_NET) {
        if (!known || ticks_to_ball(p) >= SOON || !ball_is_past_reach(p)) return RUN_AS_WISHED;
        return lets_it_pass(p) ? RUN_LEAVES : RUN_ON;
    }
    if (s->meets.beside != BESIDE_ELSE) return RUN_AS_WISHED;
    if (has_arrived(p) == UNDER_WAY) { // past it only when the ball lies behind
        const float to_ball = -heading_of(spot_sub(ball_at_place(p), mover_goal(p)));
        if (fabsf(within_half_turn(to_ball - s->steer.way.heading)) <= QUARTER_TURN) return RUN_AS_WISHED;
    }
    return arrived(s, RUN_AS_WISHED);
}

static bool may_volley_at(const Competitor *p, int i)
{
    const float NEAR_NET = 700.0f;
    const int a = p->move.places[0].kind[i], b = p->move.places[1].kind[i];
    if (a == AT_BASELINE || b == AT_BASELINE) return false;
    return a == AT_VOLLEY || b == AT_VOLLEY || fabsf(p->path.at[i].at.x) < NEAR_NET;
}

// A ball that passes near by is volleyed where that can be; else the stick says: straight ahead means the volley.
static bool wants_volley(Competitor *p)
{
    const State *s = &p->s;
    const float PUSHED = 0.4f, FAR_BESIDE = 225.0f;
    const int i = abreast(p);
    const bool may = i != -1 && may_volley_at(p, i);
    if ((may && fabsf(s->passes.beside) < FAR_BESIDE) || s->pad.way.strength <= PUSHED) return may;
    const float ahead = own_view(place_of_last_volley(p), p->is_far).x - s->place.x;
    return fabsf(turned_round(s->pad.way.heading, p->is_far)) < table_value(&p->k->move.stick_angle, s->place.x, ahead);
}

static void takes_place(State *r, PlaceChoice c)
{
    r->run.place = c.place;
    r->side.on_first = c.on_first_side;
}

static RunTo computer_chooses(Competitor *p)
{
    State *s = &p->s;
    takes_place(s, best_of_places(p, s->meets.prefers_volley ? ONLY_VOLLEYS : ONLY_STROKES)); // of volleys there may be none
    if (!s->meets.prefers_volley) return picks_run(p);
    s->run.may_turn_first = true;
    return RUN_VOLLEY;
}

static RunTo chooses(Competitor *p, bool known)
{
    State *s = &p->s;

    enum { THINKS = 3 };

    if (!p->is_human) return computer_chooses(p);
    if (s->run.ticks <= THINKS) return RUN_CHOOSES;
    judges_places_of_kind(p, wants_volley(p));
    PlaceChoice c = best_of_places(p, ANY_PLACE);
    if (c.place == -1) {
        s->run.rule = RULE_RUSH;
        judges_places(p, RULE_RUSH, false);
        c = best_of_places(p, ANY_PLACE);
    }
    if (c.place != -1) {
        takes_place(s, c);
        return picks_run(p);
    }
    if (!known) return RUN_CHOOSES;
    if (ball_goes_out(p)) return RUN_LEAVES_OUT;
    return leaves_it(p) ? RUN_LEAVES : RUN_ON;
}

// ---- running ----

// Slower, or into the last steps?
static RunTo slows_down(Competitor *p, RunTo state, bool known)
{
    State *s = &p->s;
    const float PLENTY = 35.0f, ENOUGH = 15.0f; // ticks to spare
    if (state != RUN_SLOW && has_run_astray(p)) {
        const bool close = is_close_at_a_run(p);
        const float spare = ticks_left_over(p);
        if (state == RUN_JOG ? close : spare > PLENTY || (spare > ENOUGH && close)) return RUN_SLOW;
    }
    const Arrival is = has_closed_in(p);
    if (is == THERE) {
        s->run.may_turn_first = false;
        return RUN_STEPS_LAST;
    }
    return known && is == THERE_TOO_LATE ? runs_on(s) : state;
}

static RunTo hurries(Competitor *p, RunTo state, bool known)
{
    State *s = &p->s;
    if (goes_round_ball(p)) return go_round(s);
    if (plants_a_swing(p)) return RUN_PLANTED;
    const RunTo next = slows_down(p, state, known);
    const bool has_just_slowed = next == RUN_SLOW && state != RUN_SLOW;
    if (!has_just_slowed && !s->run.is_near && !s->run.runs_back && s->run.step_ended) chooses_place(p, s->run.rule);
    if (s->run.is_near && s->run.has_push) { // close by: straight on
        s->steer.body = s->steer.way = s->run.held_push;
        return next;
    }
    pushes_on(p);
    if (!s->run.is_near) {
        if (!s->run.step_ended && s->run.ticks > 0) s->run.asks_step = true;
        if (!s->run.runs_back) takes_earlier_place_ahead(p);
    }
    s->run.has_push = true;
    s->run.held_push = s->steer.way;
    return next;
}

// ---- all of them ----

RunTo next_run_state(Competitor *p, RunTo state)
{
    State *s = &p->s;
    const bool known = knows_ball(p);
    if (s->run.may_turn_first) {
        s->run.may_turn_first = false;
        const RunTo first = turn_first(p, state);
        if (first != state) return first;
    }
    switch (state) {
    case RUN_RESTS: return (float)(p->court->tick - p->side.hit_at) >= p->brain.run.rest_ticks ? RUN_LOOKS : state;
    case RUN_LOOKS: return looks(p, known);
    case RUN_LOOKS_ON: return looks_on(p, known);
    case RUN_ROUND:
        if (!may_stop_there(p, CLOSE_ROUND)) return state;
        s->run.may_turn_first = true;
        return RUN_ROUND_LAST;
    case RUN_ROUND_LAST: return ends_at_place(p, state, known);
    case RUN_STEPS:
    case RUN_STEPS_LAST: return steps(p, state, known);
    case RUN_TURNS: return turns(p);
    case RUN_BACKSTEPS: return steps_back(s, ticks_until_clip_ends(p) >= 0);
    case RUN_THERE: return there(p);
    case RUN_SMASH: return to_smash(p, state);
    case RUN_SMASH_LAST: return smashes(p, known);
    case RUN_ON: s->steer.way = s->steer.body = s->run.held_push; return state;
    case RUN_AS_WISHED: return as_wished(p, known);
    case RUN_CHOOSES: return chooses(p, known);
    case RUN_VOLLEY: return volleys(p, known);
    case RUN_LEAVES:
    case RUN_LEAVES_OUT: return leaves(p, state);
    case RUN_PLANTED: return planted(p);
    case RUN_FAST:
    case RUN_JOG:
    case RUN_SLOW: return hurries(p, state, known);
    default: return state;
    }
}
