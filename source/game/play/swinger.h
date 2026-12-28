// A player with a ball to play: the states of the swing (receive.h) and everything they ask, of the body too: which clip can start,
// and when the racket meets the ball.
#ifndef GAME_SWINGER_H
#define GAME_SWINGER_H

#include "mover.h"
#include "../point/labels.h"
#include "../swing/aim.h"
#include "../swing/facts.h"
#include "receive.h"
#include "search.h"
#include "../swing/suits.h"
#include "../swing/shots.h"

enum { STROKES = 6, BUTTONS = 8 };

typedef struct SwingList {
    const SwingRow *row;
    int count;
} SwingList;

typedef struct ShotInfo {
    uint32_t name;
    ShotGrades grades;
} ShotInfo;

// The rules of the swing. (tuning.txt, swings.txt, shots.txt)
typedef struct SwingRules {
    float least_timing;
    Moments moments[2];           // moments: [1] of a volley
    SwingList swings[3][STROKES]; // by SwingRows and Stroke
    const uint32_t *clips;
    int clip_count; // the kinds of clip tried, one after the other
    int within[3], close[3], computer_within, press_ahead;
    SuitRule suits;
    Line past;
    int slow_most, run_most;
    float pace_most, reach;

    struct {
        Line held;
    } hold[2]; // the charge by the time a button is held; [1]: of a player with a talent for it

    int answers_in, notes_kept; // ticks added before a computer's player holds a button; and how far back the stick counts
    ShotInfo shot[SHOTS];
} SwingRules;

typedef struct Talent {
    uint32_t name;
    float much;
} Talent;


enum { LONGEST_HOLD = 60 }; // ticks: a button held for so long gives all there is

typedef struct Swinger {
    ButtonsKept buttons;
    Button shot[BUTTONS];
    int shots;   // shot: the kinds as they are asked for, in the order they count
    int aims;    // how many hold on to the aiming
    bool is_off; // the ball will come off the frame
    Stroke stroke;
    int row; // of the shot table
    Zone zone;
    LookOrder look_order;
} Swinger;

bool has_talent(const Competitor *p, uint32_t name);

// ---- the states of a swing (receive.c) ----

void swing_begins(Competitor *p);  // the other side has hit
void swing_goes_on(Competitor *p); // every tick; it lets the planner think as well
void swing_ends(Competitor *p);

// ---- for the strike ----

void swing_chooses_row(Competitor *p);
void swing_tells_row(Competitor *p);    // what the row says of the shot, by the swing's grades
void swing_takes_row(Competitor *p);    // both, and what it was struck from
void swing_measures_run(Competitor *p); // how far and how fast he came to the ball
void swing_charges(Competitor *p);      // by the ticks the button was held

void swing_aims(Competitor *p, bool on); // somebody holds on to the aiming, or lets go of it
bool is_aiming(Competitor *p);
void swing_goes_on_aiming(Competitor *p);

// ---- what the states ask and have done ----

bool searches_swing(Competitor *p, SwingRows rows); // search.c
bool computer_lets_go(Competitor *p);               // search.c
void asks_for_shot(Competitor *p);
void keeps_buttons(Competitor *p);
void stamps_press(Competitor *p);
void stamps_let_go(Competitor *p);
bool wants_shot(Competitor *p);
bool lets_button_go(Competitor *p);
bool may_hit_now(Competitor *p);
void presses_only_flat(Competitor *p);
void chooses_stroke(Competitor *p);
void settles_how_hard(Competitor *p);
void computer_shoots(Competitor *p); // makes up his mind about the shot
void meets_ball(Competitor *p);
bool ball_has_gone(Competitor *p);
void looks_round(Competitor *p);
void starts_timing(Competitor *p);
void sees_timing(Competitor *p);
void begins_to_decide(Competitor *p);
void swing_draws(Competitor *p);       // the dice for a ball off the frame
void swing_overreaches(Competitor *p); // his body could not get down to the ball
void swing_begins_tick(Competitor *p);
void swing_hears_pad(Competitor *p); // what his hands do in this tick
void swing_reads_pad(Competitor *p); // when the court plays on
void racket_forgets_point(Competitor *p);
void begins_running(Competitor *p);
void plans_run(Competitor *p);

#endif
