// What the planner of a run asks before it changes its mind: is there a ball to go for, does it pass, is the place as good as reached.
#ifndef GAME_PLANNER_H
#define GAME_PLANNER_H

#include "../names.h"
#include "reachable.h"
#include "../player/plant.h"
#include "../player/body.h"

int place_abreast(const Coming *way, int count, float x); // the first place level with x; the last does not count. -1: none
Spot place_in(const ComingWay *way, float ticks);         // where the player is in so many ticks
bool is_nearer_net(Spot own, float x);
bool runs_back(Spot goal, Spot place);

// Too late to choose another place: the ball is about to be there, or about to pass.
bool is_too_late(int ticks_to_place, bool passes, int ticks_abreast, int limit);

// What can be played at a place on the ball's way.
typedef enum StrokeAt { AT_BASELINE = NAME_BASELINE, AT_VOLLEY = NAME_VOLLEY } StrokeAt;

float passes_beside(const Ray *line, Spot own, bool is_far); // cm to the side, where the ball's line crosses

// The push towards the place: from where the player will be, unless that is hardly nearer.
Push push_ahead(Spot goal, Spot place, Spot soon, bool is_settled);

typedef enum Arrival { UNDER_WAY, THERE, THERE_TOO_LATE } Arrival; // THERE: as good as there, with time left

Arrival arrives(Spot goal, Spot place, Spot ball, Spot ends, int ticks_to_ball); // where the player ends when slowing down now

typedef struct Closing {
    bool is_near;
    Spot chosen_from;
    bool may_stray;
} Closing;

typedef struct Nearing {
    Spot goal, place, soon, ends; // where he will be, and where he ends when slowing down now
    int ticks_to_ball, near_ticks, early_ticks;
} Nearing;

Arrival closes_in(Closing *c, const Nearing *n);

// Nothing to run for: none of it while a let is played, the point is over or in doubles.
bool lets_it_go_out(Spot place, bool far_out, float inside);               // from far behind, and it lands out or almost
bool is_past_reach(Spot place, const BallLine *ball, float ticks_to_ball); // at the net, and the ball passes more than 4 m away

// Running round the ball: a person asks for it with the stick to the side.
bool runs_round(bool is_human, Push stick, bool is_far, bool second_is_around);

// Running almost straight towards or away from the net an earlier place will do, as long as the heading stays that way. `kind`
// is the same for all of them, or out of reach. (for a player who pushes there for one who comes nearer: goes_back)
typedef struct Near {
    const Spot *at;
    const int *kind;
    int first;
} Near; // first: of the stretch the places are in

int earlier_place(const Near *n, int chosen, float way, Spot from);
int earlier_place_ahead(const Near *n, int chosen, float way, Spot place, Spot soon, bool is_settled);

// Does this heading mean the ball? It has to lie between the first and the last place it can be met at, or not far beside.
typedef struct Means {
    Table by_distance, by_side;
} Means; // degrees more: by distance and angle, by where the ball ends

typedef struct MeansNow {
    Spot place, first, last;
    float side, ahead;
    bool is_wide;
} MeansNow; // side, ahead: from the player to where the ball ends; is_wide: with these, else 15 degrees

bool means_ball(const Means *m, const MeansNow *n, float heading, float *way); // way: in between, for the player to run

// How to run to a place: the state of the planner that begins with it.
typedef enum RunTo {
    RUN_RESTS,
    RUN_LOOKS,
    RUN_LOOKS_ON, // nothing to do; looks for a place; the same, and may change direction again
    RUN_ROUND,
    RUN_ROUND_LAST, // round the ball, and the last step of it
    RUN_STEPS,
    RUN_STEPS_LAST,
    RUN_TURNS,
    RUN_BACKSTEPS, // the place lies the other way than the run goes
    RUN_THERE,     // as good as there: the step is played out
    RUN_SMASH,
    RUN_SMASH_LAST,
    RUN_ON,        // nothing to be had: goes on the way it was pushed
    RUN_AS_WISHED, // to the place that was picked when the plan began
    RUN_CHOOSES,   // lets the volley go and picks again
    RUN_VOLLEY,
    RUN_LEAVES,
    RUN_LEAVES_OUT, // LEAVES: out of reach; LEAVES_OUT: it lands out
    RUN_PLANTED,
    RUN_FAST,
    RUN_JOG,
    RUN_SLOW
} RunTo;

typedef struct RunHow {
    Table pace;
    float from;
} RunHow; // from: cm

typedef struct RunHows {
    RunHow fast, jog, slow;
    const Table *turning;
    bool may_run_fast;
    float last_steps;
} RunHows;

typedef struct RunToNow {
    Dash dash;
    bool is_smash, is_round, is_volley, in_steps;
    float beside;
} RunToNow;

RunTo how_to_run(const RunHows *h, const RunToNow *n);

// ---- when to begin ----

// Is the player going for the ball? The stick says so, or when it is still, the run does.
// Which places count: the first to the last of both sides. Headings in the player's own view.
bool goes_for_ball(const Means *m, const MeansNow *n, Push stick, Push run, float *way); // run.strength: his speed, m/s

// [0]: with time to spare, [1]: when the player pressed late for the last swing (above -900)
typedef struct BeginRule {
    CloseBy waits[2], goes_on[2];
    bool by_speed;
    float slow[2];
} BeginRule;

typedef struct BeginNow {
    Chase ball;
    bool is_human, is_late, near_net, wishes;
    float speed;
} BeginNow;

bool must_go_on(const BeginRule *k, const BeginNow *n);              // the second question of goes_for_ball
bool begins(const BeginRule *k, const BeginNow *n, bool means_ball); // wishes: a plan was asked for

// ---- the planted last step ----

typedef struct PlantRule {
    float latest, earliest, off_x, off_z;
} PlantRule;

// Ball in the player's own view
PlantWish plant_wish(const PlantRule *k, Spot place, Spot ball, bool on_first_side, int ball_tick, int now);

// The same for a swing at a ball that nobody reaches: is there one to wish for? (which then asks find_planted) The target is set
// as soon as it lies far enough from the bounce.
typedef struct SwingRule {
    float from_bounce, lowest, highest, latest[2], earliest[2], off_x, off_z;
} SwingRule; // [1]: when hurried

typedef struct SwingAt {
    Spot stand, ball, bounce, place;
    float beside;
    int ball_tick, tick;
    bool hurries;
} SwingAt; // stand, ball, place: own view; bounce as it was planned, in the world; beside: of the ball for this swing

bool swing_wish(PlantWish *w, const SwingRule *k, const SwingAt *n);

#endif
