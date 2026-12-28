// Receiving the ball: from the first wish for a shot to the end of the swing, one state a tick.
#ifndef GAME_RECEIVE_H
#define GAME_RECEIVE_H

#include "../flight/ticks.h"

#include "run.h"
#include "../move/table.h"
#include "../swing/press.h"

typedef enum SwingState {
    SWING_NONE,
    SWING_WAITS,   // for a button, or for the computer to want something
    SWING_CHARGES, // the button is held
    SWING_ASKED,   // it was let go: any swing that fits may start now
    SWING_STARTED, // on its way to the ball
    SWING_FOLLOWS, // the ball is hit
    SWING_MISSES   // the ball is gone
} SwingState;

typedef enum SwingRows {
    ROWS_ASKED,
    ROWS_BIG,
    ROWS_IN_TIME
} SwingRows; // which swings may start: any, once asked for; by themselves: big ones, or those there is still time for

typedef struct Meter {
    float partner_far, beside; // cm
} Meter;                       // how far the ball will pass from him

// How early or late a swing would be now.
typedef struct Moments {
    Line calm, eager;
    float ahead;
} Moments; // by the ticks to the ball; ahead: cm that the ball is met before the body

#endif
