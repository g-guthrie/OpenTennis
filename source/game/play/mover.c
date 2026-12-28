// What the planner of a run asks of him, and has him do: how far, how fast, has he arrived, does he want to.
#include "player_parts.h"
#include "search.h"
#include "../rules/computer.h"

// ---- the way of the ball ----

void see_path(Competitor *p)
{
    const BallPath *path = &p->path;
    for (int i = 0; i < path->count; ++i) {
        p->move.view[i] = (Coming){ own_view(path->at[i].at, p->is_far), path->at[i].tick };
        p->move.coming[i] = (BallComing){ path->at[i].at, path->at[i].tick, path->bounces[i] };
    }
}

// ---- small questions ----

Spot mover_goal(const Competitor *p)
{
    return p->s.run.place < 0 ? (Spot){ 0 } : p->move.places[!p->s.side.on_first].at[p->s.run.place];
}

int ticks_to_ball(const Competitor *p) { return p->path.at[p->s.run.place].tick - p->court->tick; }

Spot in_ticks(const Competitor *p, float ticks) { return place_in(&p->coming, ticks); }

static Spot soon(const Competitor *p) { return in_ticks(p, p->s.run.step_ended ? 0.0f : 20.0f); }

float own_heading(const Competitor *p, float heading) { return turned_round(heading, p->is_far); }

float mover_beside_ball(const Competitor *p) { return passes_beside(&p->line, own_view(p->s.place, p->is_far), p->is_far); }

static void go_towards(State *r, Push push) { r->steer.way = r->steer.body = r->run.stick_at_plan = push; }

void goes_to_place(Competitor *p)
{
    const Push push = push_to(mover_goal(p), p->s.place);
    go_towards(&p->s, push);
    p->s.run.held_push = push;
}

// No let, the point is not over, it is not the serve, and nobody else is there for the ball.
static bool counts(const Competitor *p) { return !p->path.is_let && !p->court->serve_under_way && p->path.count; }

// Not until a let is over, and no more once he has let it go by.
bool knows_ball(Competitor *p)
{
    const RunTo now = p->s.run.now;
    return (!p->path.is_let || p->path.let_until < p->court->tick) && now != RUN_LEAVES && now != RUN_LEAVES_OUT;
}

bool ball_goes_out(Competitor *p) { return counts(p) && lets_it_go_out(p->s.place, p->path.is_far_out, p->path.inside); }

bool ball_is_past_reach(Competitor *p)
{
    return counts(p) && is_past_reach(own_view(p->s.place, p->is_far), &p->path.line, p->s.swing.ticks_to_ball);
}

bool is_near_the_net(Competitor *p) { return is_nearer_net(own_view(p->s.place, p->is_far), p->s.run.volleys_to); }

bool has_run_astray(Competitor *p) { return has_strayed(p->s.place, p->s.run.chosen_from, p->s.run.runs_back); }

float ticks_left_over(Competitor *p) { return ticks_to_spare(mover_goal(p), p->s.place, &p->coming, ticks_to_ball(p)); }

int ticks_until_clip_ends(Competitor *p) { return live_frames_to_leave(p->body); }

int clip_of_body(Competitor *p) { return (int)live_plays(p->body); }

float held_back(const Competitor *p) { return live_busy(p->body); }

// The step after a ball he will not reach.
static bool plants_a_miss(Competitor *p)
{
    const State *s = &p->s;
    if (!p->path.is_in || s->run.place == -1) return false;
    const Coming *c = &p->path.at[s->run.place];
    p->move.plant = plant_wish(
        &p->k->move.plant, mover_goal(p), own_view(c->at, p->is_far), s->side.on_first, c->tick, p->court->tick);
    return player_plants(p, &p->move.plant, true);
}

bool plants_a_step(Competitor *p)
{
    p->s.meets.was_at_net = plants_a_miss(p);
    return p->s.meets.was_at_net;
}

bool plants_a_swing(Competitor *p)
{
    const State *s = &p->s;
    if (!knows_ball(p) || !p->path.count || !p->path.is_in) return false;
    const float beside[2] = { p->k->move.beside[0][p->build], p->k->move.beside[1][p->build] };
    const Coming *c = &p->path.at[s->run.place];
    const SwingAt n = { mover_goal(p), own_view(c->at, p->is_far), p->path.at[p->path.bounce].at, s->place,
        side_of(p->is->is_left, beside, s->side.on_first), c->tick, p->court->tick, s->run.hurries };
    return swing_wish(&p->move.plant, &p->k->move.swing, &n) && player_plants(p, &p->move.plant, false);
}

static bool note(State *r, bool means, int tick)
{
    if (!means && r->run.told_at == -1)
        r->run.told_at = tick;
    else
        r->run.began = -1;
    return means;
}

// Does the push, or else the run, mean the ball?
static bool goes_for_it(Competitor *p, bool goes_on)
{
    State *s = &p->s;
    judges_places(p, RULE_RUSH, false);
    if (!p->path.count) return false;
    const Range all = all_stretches(p->move.found);
    if (all.first < 0) return false;
    const bool turned = p->path.at[0].at.x > 0;
    const Spot me = own_view(s->place, p->is_far), way = p->lately.way_average, end = p->path.end;
    const MeansNow n = { s->place, own_view(p->path.at[all.first].at, turned), own_view(p->path.at[all.last].at, turned),
        end.z - me.z, end.x - me.x, false };
    const Push NO_PUSH = { 0, 0 }, run = { .heading = atan2f(way.z, way.x), .strength = p->lately.speed_average };
    const Push stick = { own_heading(p, s->pad.way.heading), s->pad.way.strength };
    // The stick is asked first, then the run; it is remembered when it was first not so.
    if (stick.strength > 0.2f &&
        note(s, goes_for_ball(&p->k->move.means, &n, stick, NO_PUSH, &s->steer.way.heading), p->court->tick))
        return true;
    return goes_on && note(s, goes_for_ball(&p->k->move.means, &n, NO_PUSH, run, &s->steer.way.heading), p->court->tick);
}

static Chase chase(const Competitor *p)
{
    return (Chase){ p->path.at, p->path.count, p->court->tick, p->s.place, mover_goal(p), p->is_far };
}

bool means_to_run(Competitor *p)
{
    State *s = &p->s;
    const BeginNow n = { chase(p), p->is_human, s->press.after > -900.0f, is_nearer_net(s->place, s->run.volleys_to),
        s->meets.beside != BESIDE_NOT, p->lately.speed_average };
    s->run.means_ball = goes_for_it(p, p->path.count && must_go_on(&p->k->move.begin, &n));
    return p->path.count ? begins(&p->k->move.begin, &n, s->run.means_ball) : n.wishes;
}

bool may_stop_there(Competitor *p, CloseTo c)
{
    const float heading = HALF_TURN - atan2f(p->line.way.z, p->line.way.x);
    const ComesFrom comes = { own_view(p->line.from, p->is_far), within_half_turn(own_heading(p, heading)) };
    const Chase ball = chase(p);
    return may_stop(&p->k->move.close[c], &ball, &comes);
}

bool is_close_at_a_run(Competitor *p)
{
    const Chase ball = chase(p);
    return is_close_by(&p->k->move.close[CLOSE_FAST], &ball);
}

// ---- on the way ----

static Near near_places(const Competitor *p)
{
    const int i = !p->s.side.on_first;
    return (Near){ p->move.store[i].at, p->move.store[i].kind, p->move.found[i].count ? p->move.store[i].stretch[0].first : 0 };
}

void takes_earlier_place(Competitor *p)
{
    State *s = &p->s;
    if (!p->move.found[!s->side.on_first].is_known) return;
    const Near n = near_places(p);
    const int i = earlier_place(&n, s->run.place, s->steer.way.heading, s->place);
    if (i != s->run.place) {
        s->run.place = i;
        goes_to_place(p);
    }
}

void pushes_on(Competitor *p) { go_towards(&p->s, push_ahead(mover_goal(p), p->s.place, soon(p), p->s.run.step_ended)); }

void takes_earlier_place_ahead(Competitor *p)
{
    State *s = &p->s;
    if (!p->move.found[!s->side.on_first].is_known) return;
    const Near n = near_places(p);
    const int i = earlier_place_ahead(&n, s->run.place, s->steer.way.heading, s->place, soon(p), s->run.step_ended);
    if (i != s->run.place) {
        s->run.place = i;
        pushes_on(p);
    }
}

static bool a_step_ended(Competitor *p) { return p->s.run.ticks > 1 && player_step_ended(p); }

Arrival has_arrived(Competitor *p)
{
    State *s = &p->s;
    if (s->run.may_arrive) {
        goes_to_place(p);
        return arrives(mover_goal(p), s->place, own_view(p->path.at[s->run.place].at, p->is_far), where_it_ends(&p->coming, 20),
            ticks_to_ball(p));
    }
    s->run.may_arrive = a_step_ended(p);
    if (s->run.now == RUN_VOLLEY && !s->run.may_arrive && s->run.ticks) s->run.asks_step = true;
    goes_to_place(p);
    return UNDER_WAY;
}

Arrival has_closed_in(Competitor *p)
{
    State *s = &p->s;
    if (!s->run.step_ended) s->run.step_ended = a_step_ended(p);
    if (!s->run.step_ended) return UNDER_WAY;
    Closing c = { s->run.is_near, s->run.chosen_from, s->run.runs_back };
    const Nearing n = { mover_goal(p), s->place, in_ticks(p, 40), where_it_ends(&p->coming, 20), ticks_to_ball(p),
        p->k->move.near_ticks, p->k->move.early_ticks };
    const Arrival is = closes_in(&c, &n);
    s->run.is_near = c.is_near;
    return is;
}

void sees_if_late(Competitor *p)
{
    State *s = &p->s;
    if (s->run.is_too_late) return;
    const int i = abreast(p);
    s->run.is_too_late = is_too_late(
        ticks_to_ball(p), i != -1, i != -1 ? p->path.at[i].tick - p->court->tick : 0, p->k->move.late_ticks);
}

void takes_side_of_ball(Competitor *p)
{
    State *s = &p->s;
    const bool has = s->run.place != -1;
    const Spot goal = has ? mover_goal(p) : (Spot){ 0 };
    s->side.is_low = s->side.on_first = comes_on_low_side(has ? &goal : NULL, s->place, p->is_far, &p->path.line);
}

static float pace_by(Competitor *p, const Table *t, float held)
{
    const Dash dash = { mover_goal(p), p->s.place, &p->lately, ticks_to_ball(p), held };
    return pace_to(&dash, &p->k->move.turning, t);
}

void sets_pace(Competitor *p, RunTo state)
{
    State *s = &p->s;
    if (s->run.has_pace) return;
    const float pace = state == RUN_JOG ? pace_by(p, &p->k->move.pace_jog, p->k->move.held_run)
                                        : pace_by(p, state == RUN_STEPS_LAST ? &p->k->move.pace_last : &p->k->move.pace_run,
                                              held_back(p) + (state == RUN_SLOW ? p->k->move.held_run : p->k->move.held_last));
    s->run.has_pace = s->run.keeps_pace = true;
    s->run.pace = s->run.last_pace = pace;
}

float pace_of_last_steps(Competitor *p) { return pace_by(p, &p->k->move.pace_last, held_back(p) + p->k->move.held_last); }

RunTo picks_run(Competitor *p)
{
    State *s = &p->s;
    RunHows h = p->k->move.how;
    h.turning = &p->k->move.turning;
    h.may_run_fast = s->tired.vigor > p->k->move.most_vigor;
    const RunToNow n = { { mover_goal(p), s->place, &p->lately, ticks_to_ball(p), held_back(p) + p->k->move.held_run },
        s->run.rule == RULE_SMASH || s->run.rule == RULE_SMASH_OTHER, s->run.rule == RULE_ROUND,
        p->move.places[!s->side.on_first].kind[s->run.place] == AT_VOLLEY, s->run.rule == RULE_STEPS, mover_beside_ball(p) };
    const RunTo to = how_to_run(&h, &n);
    if (to == RUN_FAST || to == RUN_JOG || to == RUN_SLOW) s->run.is_near = s->run.step_ended = false;
    if (to == RUN_VOLLEY || to == RUN_STEPS_LAST) s->run.may_turn_first = true; // a turn may have to come first
    return to;
}

void tells_he_runs_back(Competitor *p) { p->move.runs_back_told = true; }

void forgets_smash(Competitor *p) { p->brain.reacts_after = 0; }

// ---- the stick ----

// The computer's player only: for a moment after a hit he stays with the way he was going.
void holds_push(Competitor *p)
{
    if (p->is_human) return;
    const Act *act = newest_act(&p->acts);
    const FeetWays *ways = act ? act->feet.ways : NULL;
    Sector sectors[MOST_FEET_WAYS];
    const int count = ways ? ways->count : 0;
    for (int i = 0; i < count; ++i) sectors[i] = ways->way[i].enter;
    tells_places(p);
    const StopsFor stops = rule_hold(&p->among);
    p->s.run.hold.starts_within = lab_reacts(p, stops.starts_within);
    p->s.run.hold.lasts = lab_reacts(p, stops.lasts);
    hold_push(&p->s.run.hold, &p->s.steer, sectors, count, p->court->tick, p->side.hit_at);
}

void stands_ready(Competitor *p)
{
    State *s = &p->s;
    const StickAt stick = { s->pad.across, s->pad.along };
    steer(&s->steer, STEER_BY_STICK, stick, p->is_far, s->place, &p->coming);
    s->steered = STEER_BY_STICK;
}

// ---- which way round ----

// Whether he ran round the ball: it would have passed him on the other side where he stood before.
static bool comes_across(const Competitor *p)
{
    const Spot along = { 0, 0, 1 }, stood = p->s.stood;
    const bool is_far = p->is_far;
    const Spot place = own_view(p->s.place, is_far), from = spot_flat(p->court->ball.arc.from),
               to = spot_flat(p->court->ball.arc.to);
    const Ray ball = { from, spot_unit(spot_sub(to, from)) }, him = { spot_flat(place), spot_unit(along) },
              before = { spot_flat(stood), spot_unit(along) };
    Spot at = { 0, 0, 0 };
    float x = 0.0f, by = 0.0f;
    rays_cross(&ball, &him, &at, &x, &by);
    const bool at_him = own_view((Spot){ place.x, 0, place.z + by }, is_far).z < place.z;
    rays_cross(&ball, &before, &at, &x, &by);
    const bool at_start = own_view((Spot){ stood.x, 0, stood.z + by }, is_far).z < stood.z;
    return at_him != at_start;
}

void sees_if_crossing(Competitor *p) // asked once for a ball, when it is hit
{
    State *s = &p->s;
    if (!s->meets.presses || s->meets.is_crossing) return;
    s->meets.presses = comes_across(p);
    s->meets.is_crossing = s->meets.presses;
}

// ---- the computer ----

void computer_begins(Competitor *p)
{
    const float NOWHERE = 1000.0f;
    if (p->is_human) return;
    BrainNumbers *b = &p->brain;
    const Spot at = own_view(p->s.place, p->is_far);
    const int best = p->reaches.count ? best_moment(&p->reaches) : -1;
    tells_places(p);
    b->far_from_best = best >= 0 ? spot_apart(spot_flat(at), spot_flat(p->court->way.moment[best].at)) : NOWHERE;
    b->run = computer_runs(&p->among);
    b->run.rest_ticks = lab_reacts(p, b->run.rest_ticks);
    p->s.meets.shows = b->run.shows;
    p->s.meets.prefers_volley = b->run.volley;
}

void tells_computer(Competitor *p)
{
    float needs = 1000.0f;
    for (int i = 1; i >= 0; --i)
        if (p->move.places[i].is_around && p->move.places[i].is_forehand) needs = p->move.places_least[i];
    p->brain.speed_round_ball = needs;
    computer_begins(p);
}

void works_out_net_reach(Competitor *p)
{
    tells_places(p);
    p->s.run.net_reach = rule_net_reach(&p->among);
}

void works_out_own_pace(Competitor *p)
{
    tells_places(p);
    p->s.run.own_pace = rule_own_pace(&p->among);
}
