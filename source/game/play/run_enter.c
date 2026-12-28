// What each state of a run for the ball begins with: the pace, the side he hits on, and the signal for the clip.
#include "player_parts.h"
#include "../move/chase.h"

// ---- the stroke he gets ready for ----

static bool set_side(Competitor *p)
{
    State *s = &p->s;
    s->side.is_set = true;
    s->side.is_forehand = s->side.on_first != p->is->is_left;
    return s->side.is_forehand;
}

static bool set_stroke(Competitor *p, float skill_fore, float skill_back)
{
    State *s = &p->s;
    const bool fore = set_side(p);
    s->meets.side = fore ? STROKE_FOREHAND : STROKE_BACKHAND;
    s->meets.skill = fore ? skill_fore : skill_back;
    return fore;
}

static bool set_ground_stroke(Competitor *p)
{
    const State *s = &p->s;
    return is_returner(p) ? set_stroke(p, s->rating.receiving, s->rating.receiving)
                          : set_stroke(p, s->rating.forehand, s->rating.backhand);
}

void signal_side(State *r, Signal fore, bool is_fore)
{
    r->signal[fore] = is_fore;
    r->signal[fore + 1] = !is_fore;
}

void means_volley(State *r, bool volley) { r->meets.is_volley = volley; }

void swings_as(State *r, bool volley)
{
    r->meets.is_volley = volley;
    r->meets.may_ground = !volley;
}

void prepares_ground_stroke(Competitor *p, Signal fore)
{
    signal_side(&p->s, fore, set_ground_stroke(p));
    swings_as(&p->s, false);
}

static void prepares_volley(Competitor *p, Signal fore)
{
    signal_side(&p->s, fore, set_stroke(p, p->s.rating.volley, p->s.rating.volley));
    swings_as(&p->s, true);
}

// ---- the pace, and the end of the run ----

void at_full_pace(State *r)
{
    r->run.keeps_pace = true;
    r->run.pace = 1.0f;
}

static void looks_to_arrive(State *r) { r->run.is_too_late = r->run.may_arrive = false; }

static void no_last_steps(State *r)
{
    static const Signal LAST[] = { SIGNAL_LAST_FORE, SIGNAL_SMASH_FORE, SIGNAL_VOLLEY_FORE };
    for (int i = 0; i < 3; ++i) r->signal[LAST[i]] = r->signal[LAST[i] + 1] = false;
}

// Back to a high ball: to the last place where it is still above 50 cm, or 20 before the end when that is later.
static void runs_back_to_high_ball(Competitor *p)
{
    const float RISEN = 50.0f;
    const int EARLIER = 20;
    State *s = &p->s;
    const Range all = s->side.last[!s->side.on_first];
    int i = all.last;
    while (i >= all.first && p->path.at[i].at.y <= RISEN) --i;
    if (i >= all.first) s->run.place = all.last - EARLIER < i ? i : all.last - EARLIER;
    s->run.step_ended = false;
    tells_he_runs_back(p);
}

// ---- the states ----

typedef enum BeginsPace { PACE_STAYS, PACE_FULL, PACE_IN_TIME } BeginsPace; // IN_TIME: so as to be there just before the ball

typedef enum BeginsStroke { NO_STROKE, SIDE_ONLY, STROKE_LATER, GROUND_STROKE, VOLLEY_STROKE } BeginsStroke; // LATER: no clip yet

typedef struct RunBegins {
    bool is_told; // else this state begins with nothing
    BeginsPace pace;
    BeginsStroke stroke;
    Signal signal;    // for the clip; of a stroke the one for a forehand, the next is for a backhand
    bool is_last;     // the last steps: looks when he is there
    bool hurries;     // he runs
    bool goes_round;  // the ball, to hit it with his better side
    bool drops_steps; // the last steps he was told to make
} RunBegins;

static const RunBegins BEGINS[] = {
    [RUN_LOOKS_ON] = { true, PACE_STAYS, NO_STROKE, .signal = SIGNAL_STOP },
    [RUN_ROUND] = { true, PACE_FULL, STROKE_LATER, SIGNAL_STEP, .goes_round = true, .drops_steps = true },
    [RUN_ROUND_LAST] = { true, PACE_FULL, GROUND_STROKE, SIGNAL_LAST_FORE, .goes_round = true, .is_last = true },
    [RUN_STEPS] = { true, PACE_FULL, STROKE_LATER, .signal = SIGNAL_STEP },
    [RUN_STEPS_LAST] = { true, PACE_IN_TIME, GROUND_STROKE, SIGNAL_LAST_FORE, .is_last = true },
    [RUN_TURNS] = { true, PACE_STAYS, NO_STROKE, SIGNAL_STEP, .drops_steps = true },
    [RUN_BACKSTEPS] = { true, PACE_STAYS, NO_STROKE, SIGNAL_STEP, .drops_steps = true },
    [RUN_AS_WISHED] = { true, PACE_STAYS, NO_STROKE, .signal = SIGNAL_STEP },
    [RUN_SMASH] = { true, PACE_FULL, NO_STROKE, .signal = SIGNAL_STEP },
    [RUN_SMASH_LAST] = { true, PACE_FULL, VOLLEY_STROKE, SIGNAL_SMASH_FORE, .is_last = true },
    [RUN_VOLLEY] = { true, PACE_FULL, VOLLEY_STROKE, SIGNAL_VOLLEY_FORE, .is_last = true },
    [RUN_PLANTED] = { true, PACE_STAYS, NO_STROKE, .signal = SIGNAL_PLANT },
    [RUN_FAST] = { true, PACE_FULL, SIDE_ONLY, SIGNAL_FAST, .hurries = true },
    [RUN_JOG] = { true, PACE_IN_TIME, STROKE_LATER, SIGNAL_RUN, .hurries = true },
    [RUN_SLOW] = { true, PACE_IN_TIME, GROUND_STROKE, SIGNAL_SLOW_FORE, .hurries = true },
};

static void prepares_stroke(Competitor *p, BeginsStroke stroke, Signal signal)
{
    switch (stroke) {
    case GROUND_STROKE: prepares_ground_stroke(p, signal); return;
    case VOLLEY_STROKE: prepares_volley(p, signal); return;
    case STROKE_LATER: set_ground_stroke(p); break;
    case SIDE_ONLY: set_side(p); break;
    case NO_STROKE: break;
    }
    p->s.signal[signal] = true;
}

// What only one state has.
static void begins_besides(Competitor *p, RunTo state)
{
    State *s = &p->s;
    switch (state) {
    case RUN_LOOKS_ON:
        s->run.rule = RULE_NONE;
        s->run.place = s->run.began = -1;
        break;
    case RUN_ROUND:
        s->signal[SIGNAL_RUN] = s->signal[SIGNAL_FAST] = s->signal[SIGNAL_SLOW_FORE] = s->signal[SIGNAL_SLOW_BACK] = false;
        break;
    case RUN_TURNS:
    case RUN_BACKSTEPS: s->run.turns = false; break;
    case RUN_THERE: s->run.prefers_jog = false; break;
    case RUN_SMASH:
        s->meets.skill = s->rating.forehand;
        s->meets.is_smash = true;
        break;
    case RUN_SMASH_LAST:
        if (!p->is_human) forgets_smash(p);
        break;
    case RUN_VOLLEY: works_out_net_reach(p); break;
    case RUN_PLANTED: s->meets.is_planted = true; break;
    case RUN_FAST:
        swings_as(s, false);
        s->run.runs_back = s->run.runs_back_far = runs_back(mover_goal(p), s->place);
        if (s->run.runs_back) runs_back_to_high_ball(p);
        break;
    default: break;
    }
}

void begin_run_state(Competitor *p, RunTo state)
{
    State *s = &p->s;
    const RunBegins *b = state < (RunTo)(sizeof BEGINS / sizeof *BEGINS) ? &BEGINS[state] : &BEGINS[RUN_RESTS];
    if (b->is_last) looks_to_arrive(s);
    if (b->drops_steps) no_last_steps(s);
    if (b->hurries) s->run.hurries = true;
    if (b->goes_round) {
        s->meets.goes_round = true;
        s->meets.is_crossing = true;
    }
    if (b->pace == PACE_FULL) at_full_pace(s);
    if (b->pace == PACE_IN_TIME) sets_pace(p, state);
    if (b->is_told) prepares_stroke(p, b->stroke, b->signal);
    begins_besides(p, state);
}
