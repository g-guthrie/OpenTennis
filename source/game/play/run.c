// A run for the ball, tick by tick, and how one begins.
#include "player_parts.h"

// ---- every tick ----

static void stands(State *r) { r->steer.way.strength = r->steer.body.strength = r->steer.held.strength = 0; }

static void go_on_in_state(Competitor *p)
{
    State *s = &p->s;
    const float WORTH_IT = 0.4f;
    switch (s->run.now) {
    case RUN_RESTS:
    case RUN_CHOOSES: s->steer.body = s->steer.held; break;
    case RUN_LOOKS:
        holds_push(p);
        stands_ready(p);
        s->steer.body = s->steer.held;
        break;
    case RUN_LOOKS_ON:
        stands_ready(p);
        at_full_pace(s);
        s->run.stick_at_plan = s->steer.body;
        break;
    case RUN_ROUND:
    case RUN_SMASH_LAST: goes_to_place(p); break;
    case RUN_STEPS_LAST: {
        const float pace = pace_of_last_steps(p);
        if (fabsf(s->run.last_pace - pace) >= WORTH_IT) {
            s->run.keeps_pace = true;
            s->run.pace = s->run.last_pace = pace;
        }
        break;
    }
    case RUN_TURNS: at_full_pace(s); break;
    case RUN_BACKSTEPS:
        stands(s);
        s->run.keeps_pace = true;
        s->run.pace = 0;
        break;
    case RUN_THERE:
    case RUN_LEAVES:
    case RUN_LEAVES_OUT: stands(s); break;
    default: break;
    }
}

void think(Competitor *p)
{
    State *s = &p->s;

    enum { MOST = 8, GOOD = (int)NAME_GOOD }; // MOST: changes in one tick

    if (s->run.place == -1 && s->run.now != RUN_CHOOSES) refreshes_places(p);

    RunTo state = s->run.now;
    for (int i = 0; i < MOST; ++i) {
        const RunTo next = next_run_state(p, state);
        if (next == state) break;
        if (state >= RUN_FAST && state <= RUN_SLOW) s->run.hurries = false;
        begin_run_state(p, state = next);
        s->run.ticks = 0;
    }
    s->run.now = state;
    go_on_in_state(p);
    ++s->run.ticks;

    if (s->run.place != -1) {
        const Spot goal = mover_goal(p);
        s->side.plays_left = comes_on_low_side(&goal, s->place, p->is_far, &p->path.line) != p->is->is_left;
    } else
        s->side.is_low = comes_on_low_side(NULL, s->place, p->is_far, &p->path.line);
    if (s->run.began != -1 && s->run.began + p->k->move.good_after == p->court->tick)
        s->meets.looks_good = s->meets.looks_begun = GOOD;
    s->meets.presses |= s->meets.shows;
}

// ---- the beginning ----

// The place before the last for a volley; -1: none, or that one is the first.
static int before_last_volley(const Places *p)
{
    int i = p->count - 1;
    while (i >= 0 && p->kind[i] != AT_VOLLEY) --i;
    return i > 0 ? i - 1 : -1;
}

float volleys_to(const Places p[2], const Coming *way)
{
    const int a = before_last_volley(&p[0]), b = before_last_volley(&p[1]), last = a < b ? b : a;
    return last == -1 ? 0.0f : way[last].at.x;
}

int abreast(const Competitor *p) { return place_abreast(p->path.at, p->path.count, own_view(p->s.place, p->is_far).x); }

// A ball that passes right beside the player, low and soon: it is played there, without looking further.
bool picks_ball_beside(Competitor *p, BallBeside when)
{
    State *s = &p->s;
    const PickRule *k = &p->k->move.pick;
    const float LOW = 240.0f;
    const int i = abreast(p);
    if (i == -1) return false;
    const Coming *c = &p->path.at[i];
    if (c->at.y >= LOW || c->tick - p->court->tick >= k->ticks[when - 1]) return false;
    if (fabsf(own_view(s->place, p->is_far).z - c->at.z) >= k->width[when - 1]) return false;
    s->meets.beside = when;
    s->run.place = i;
    s->run.rule = RULE_STEPS;
    takes_side_of_ball(p);
    return true;
}

static void picks_at_once(Competitor *p)
{
    const BallBeside when = is_returner(p) ? BESIDE_RETURNER : is_near_the_net(p) ? BESIDE_AT_NET : BESIDE_ELSE;
    const int i = abreast(p);
    const bool is_volley = i != -1 && (p->move.places[0].kind[i] == AT_VOLLEY || p->move.places[1].kind[i] == AT_VOLLEY);
    if (when == BESIDE_ELSE && is_volley) return;
    if (picks_ball_beside(p, when)) p->s.run.picked = p->s.run.place;
}

static void forgets_last_plan(Competitor *p)
{
    State *s = &p->s;
    const float SHORT = 200.0f;
    s->run.may_turn_first = s->run.has_let_go = s->run.runs_back = s->run.is_near = s->run.means_ball = s->run.has_pace =
        s->run.has_push = false;
    s->run.rule = RULE_NONE;
    s->side.on_first = s->side.is_set = s->side.is_forehand = s->run.hurries = false;
    s->run.place = s->run.last_place = -1;
    s->run.counts = 0;
    s->run.runs_back_far = s->meets.was_at_net = false;
    swings_as(s, false);
    s->run.was_told = false;
    s->run.told_at = -1;
    s->run.prefers_jog = s->place.x < own_view((Spot){ p->path.end.x, 0, 0 }, p->is_far).x - SHORT;
    s->run.hold.since = s->run.began = -1;
}

void begin_plan(Competitor *p)
{
    State *s = &p->s;
    forgets_last_plan(p);
    if (!p->is_human) computer_begins(p);
    const RunTo first = p->is_human ? RUN_LOOKS : RUN_RESTS; // the computer waits until it has seen the ball
    if (s->run.now != first) {
        if (s->run.now >= RUN_FAST && s->run.now <= RUN_SLOW) s->run.hurries = false;
        s->run.now = first;
        begin_run_state(p, first);
        s->run.ticks = 0;
    }
    lays_out_places(p);
    s->meets.is_smash = s->meets.goes_round = s->meets.presses = false;
    s->meets.is_crossing = s->meets.is_planted = false;
    s->meets.beside = BESIDE_NOT;
    s->run.gave_up = false;
    works_out_own_pace(p);
    s->run.picked = -1;
    s->run.volleys_to = 0;
    if (p->path.count) {
        s->run.volleys_to = volleys_to(p->move.places, p->path.at);
        picks_at_once(p);
    }
    s->run.stick_at_plan = s->steer.held;
    takes_side_of_ball(p);
    tells_places(p);
    s->meets.skill = s->side.ball_is_low == p->is->is_left ? s->rating.backhand : s->rating.forehand;
    s->run.least_pace = at_most(p->move.places_least[0], p->move.places_least[1]);
    s->emergency = rule_emergency_at_first(&p->among);
    if (p->is_human) s->steered = STEER_BY_STICK;
}

void forgets_running(Competitor *p)
{
    State *s = &p->s;
    if (s->run.now == RUN_FAST || s->run.now == RUN_JOG || s->run.now == RUN_SLOW) s->run.hurries = false;
    s->run.now = RUN_RESTS;
    s->run.place = s->run.last_place = -1;
    s->meets.beside = BESIDE_NOT;
    s->meets.shows = false;
    s->meets.looks_good = s->meets.looks_begun = WORD_GOOD; // until the next swing is judged
}

// The run's own notes, of where to and since when, stay from the point before.
void legs_forget_point(Competitor *p)
{
    State *s = &p->s;
    s->meets.goes_round = s->side.is_low = s->run.asks_step = false;
    s->meets.may_ground = true;
    s->meets.beside = BESIDE_NOT;
    s->run.ticks_running = 0;
    s->run.place = s->run.last_place = -1;
    s->run.now = RUN_RESTS;
    s->run.rule = RULE_ROUND;
    s->side = (OnSide){ .plays_left = s->side.plays_left,
        .ball_is_low = s->side.ball_is_low,
        .on_first = s->side.on_first,
        .needs = { s->side.needs[0], s->side.needs[1] } };
    s->steer.stick = (Spot){ 0 };
    s->steered = STEER_BY_STICK;
}

// ---- what others ask of his legs ----

void counts_running(Competitor *p, bool stands_still)
{
    State *s = &p->s;
    s->run.ticks_running = stands_still ? 0.0f : s->run.ticks_running + 1.0f;
}

bool takes_step_asked_for(Competitor *p) // once
{
    const bool asks = p->s.run.asks_step;
    p->s.run.asks_step = false;
    return asks;
}
