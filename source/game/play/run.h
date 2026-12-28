// The planner of a run: its states, from the moment the other side hits until the player stands where they want to hit from.
#ifndef GAME_RUN_H
#define GAME_RUN_H

#include "../names.h"
#include "../move/places.h"
#include "../move/chase.h"

typedef enum RunRuleName {
    RULE_NONE = -1,
    RULE_ROUND,
    RULE_STEPS,
    RULE_JOG,
    RULE_RUSH,
    RULE_SMASH,
    RULE_SMASH_OTHER
} RunRuleName;

typedef enum CloseTo { CLOSE_ROUND, CLOSE_STEPS, CLOSE_FAST, CLOSE_SMASH } CloseTo;

// What the parts of a player tell each other: which clip is wanted next, and what has happened.
typedef enum Signal {
    SIGNAL_MAY_WALK,
    SIGNAL_SERVE_STAYS_BACK,
    SIGNAL_SERVE_COMES_IN,
    SIGNAL_SERVED,
    SIGNAL_READY,
    SIGNAL_READY_AGAIN,
    SIGNAL_AT_BASELINE,
    SIGNAL_IN_FRONT,
    SIGNAL_LEAVES_LINE,
    SIGNAL_NEW_BALL,
    SIGNAL_STOP,
    SIGNAL_STEP,
    SIGNAL_RUN,
    SIGNAL_SMASH_FORE,
    SIGNAL_SMASH_BACK,
    SIGNAL_LEAVE_HIGH,
    SIGNAL_LEAVE_LOW,
    SIGNAL_OUT_FORE,
    SIGNAL_OUT_BACK,
    SIGNAL_LAST_FORE,
    SIGNAL_LAST_BACK,
    SIGNAL_SLOW_FORE,
    SIGNAL_SLOW_BACK,
    SIGNAL_VOLLEY_FORE,
    SIGNAL_VOLLEY_BACK,
    SIGNAL_SWINGS,
    SIGNAL_PLANT,
    SIGNAL_MISSES_AIR,
    SIGNAL_SWUNG,
    SIGNAL_POINT_OVER,
    SIGNAL_FAST,
    SIGNAL_TURNED_BACK,
    SIGNAL_TURNED_TO_NET,
    SIGNALS
} Signal;

enum { STROKE_FOREHAND = (int)NAME_FH, STROKE_BACKHAND = (int)NAME_BH };

typedef struct State State; // the player's record (play/state.h)

// For a ball that passes right beside the player: it is played there, without looking further.
typedef struct PickRule {
    float width[3];
    int ticks[3];
} PickRule; // for a return, at the net, else: how near it has to pass, and how soon

float volleys_to(const Places p[2], const Coming *way); // x of the place before the last for a volley, 0: none

#endif
