// A player on the way to the ball, whole: the planner (run.h) with everything it asks, the places it can choose from, and the
// tables of formulas that judge them.
#ifndef GAME_MOVER_H
#define GAME_MOVER_H

#include "run.h"
#include "../swing/computer.h"
#include "../rules/rules.h"
#include "state.h"

enum { LONGEST_PATH = 600, MOST_STRETCHES = 40, RUN_RULES = 6, BUILDS = 8 };

// The numbers of movement. (tuning.txt)
typedef struct MoveRules {
    float beside[2][BUILDS], beside_smash[2][BUILDS];
    PlaceRule place;
    SpeedRule speed;
    float too_far_round;
    RunRule run[RUN_RULES]; // by RunRuleName
    SideRule side;
    StickRule stick;
    Line as_good;
    bool is_choosy;
    float far;
    Table stick_angle;
    PickRule pick;
    Means means;
    int good_after;
    CloseBy close[4];
    BeginRule begin; // close: by CloseTo
    Table turning;
    RunHows how;
    float most_vigor;
    Table pace_last, pace_jog, pace_run;
    float held_last, held_run;
    int near_ticks, early_ticks, late_ticks;
    PlantRule plant;
    SwingRule swing;
} MoveRules;

// The ball's way as everybody plans with it, in the world.
typedef struct BallPath {
    Coming at[LONGEST_PATH];
    Spot speed[LONGEST_PATH];
    int bounces[LONGEST_PATH];
    int count, bounce; // bounce: the place it touches the ground at
    Spot end;          // where the way ends
    BallLine line;
    float highest; // of the ball after its bounce, cm
    bool is_let;
    int let_until;
    float inside;
    bool is_far_out, is_in; // where it lands: cm inside the lines; far_out, in: known of a serve only, else false and true
} BallPath;

typedef struct PlaceStore {
    Spot at[LONGEST_PATH];
    float speed[LONGEST_PATH], suits[LONGEST_PATH], worth[LONGEST_PATH];
    int kind[LONGEST_PATH];
    Stretch stretch[MOST_STRETCHES];
    Judged judged[LONGEST_PATH];
} PlaceStore;

struct Liking; // rules/computer.h

typedef struct Competitor Competitor; // the whole of a player (player.h)

typedef struct Mover {
    PlaceStore store[2];
    Places places[2];
    Stretches found[2];
    bool places_are_old;
    float places_least[2];
    Coming view[LONGEST_PATH]; // the ball's way in his own view
    BallComing coming[LONGEST_PATH];
    PlantWish plant; // the step asked for last
    bool runs_back_told;
} Mover;

void see_path(Competitor *p); // before anything else, whenever there is a new one or the player's end changes
void tells_places(Competitor *p);
void decides_by_habit(Competitor *p, const struct Liking *list); // draws a shot or a serve; the answer is in p->brain
void waits_by_habit(Competitor *p);
Spot mover_goal(const Competitor *p);         // the chosen place, in his own view
float mover_beside_ball(const Competitor *p); // cm from the ball's line

// ---- the planner (run.c) ----

void begin_plan(Competitor *p);
void think(Competitor *p); // every tick
void forgets_running(Competitor *p);
void legs_forget_point(Competitor *p);
void counts_running(Competitor *p, bool stands_still);
bool takes_step_asked_for(Competitor *p); // he wants a new one now
void sees_if_crossing(Competitor *p);

int abreast(const Competitor *p);                       // where on the ball's way it is level with him; -1: nowhere
bool picks_ball_beside(Competitor *p, BallBeside when); // when it passes near enough, low and soon

// Its states: when one gives way to another (run_states.c), and what it begins with (run_enter.c).
RunTo next_run_state(Competitor *p, RunTo state);
void begin_run_state(Competitor *p, RunTo state);
void at_full_pace(State *r);
void swings_as(State *r, bool volley);                 // in the air, or after the bounce
void means_volley(State *r, bool volley);              // the first alone
void signal_side(State *r, Signal fore, bool is_fore); // the signal for a forehand, or the one after it
void prepares_ground_stroke(Competitor *p, Signal fore);

// What it asks and has done. (mover.c)
bool knows_ball(Competitor *p);
bool ball_goes_out(Competitor *p);
bool ball_is_past_reach(Competitor *p);
bool is_near_the_net(Competitor *p);
bool has_run_astray(Competitor *p);
bool plants_a_step(Competitor *p);
bool plants_a_swing(Competitor *p);
bool lets_ball_through(Competitor *p);
bool means_to_run(Competitor *p);
bool goes_round_ball(Competitor *p);
bool may_stop_there(Competitor *p, CloseTo c);
bool is_close_at_a_run(Competitor *p);
bool gives_up_volley(Competitor *p, RunRuleName rule);
bool gives_up_far_volley(Competitor *p); // with more speed than steps usually have
Arrival has_arrived(Competitor *p);
Arrival has_closed_in(Competitor *p);
void sees_if_late(Competitor *p);
float ticks_left_over(Competitor *p);
int ticks_until_clip_ends(Competitor *p);
int clip_of_body(Competitor *p);
void takes_side_of_ball(Competitor *p);
void tells_computer(Competitor *p);
void works_out_net_reach(Competitor *p);
void judges_places(Competitor *p, RunRuleName rule, bool as_now);
void judges_rush(Competitor *p); // to begin with: a computer's player has a limit of his own
void judges_places_of_kind(Competitor *p, bool volleys);
bool chooses_place(Competitor *p, RunRuleName rule);
PlaceChoice best_of_places(Competitor *p, PlacesOf what);
RunTo picks_run(Competitor *p);
void takes_earlier_place(Competitor *p);
void takes_earlier_place_ahead(Competitor *p);
void pushes_on(Competitor *p);
void goes_to_place(Competitor *p);
void sets_pace(Competitor *p, RunTo state);
Spot place_of_last_volley(Competitor *p);
void tells_he_runs_back(Competitor *p);
void forgets_smash(Competitor *p);
void holds_push(Competitor *p);
void stands_ready(Competitor *p);
float pace_of_last_steps(Competitor *p);
void lays_out_places(Competitor *p);
void works_out_own_pace(Competitor *p);
void computer_begins(Competitor *p);
void refreshes_places(Competitor *p);

// Between mover.c and choosing.c.
float held_back(const Competitor *p);
Spot in_ticks(const Competitor *p, float ticks);
float own_heading(const Competitor *p, float heading);
int ticks_to_ball(const Competitor *p);

#endif
