// When a kind of swing may be used at all: each row of swings.txt names one condition.
#ifndef GAME_SUITS_H
#define GAME_SUITS_H

#include "../names.h"
#include <stdbool.h>

typedef enum When {
    WHEN_PUTS_AWAY = (int)NAME_FATALITY,
    WHEN_TO_NET = 0x7E522D55,
    WHEN_PERFECT = NAME_IS_PERFECT,
    WHEN_PERFECT_IN_TIME = 0x4041760A,
    WHEN_FAR = NAME_GOOD_REACHABILITY_HIGH,
    WHEN_VERY_FAR = NAME_BAD_REACHABILITY_HIGH,
    WHEN_FAR_IN_TIME = (int)0xDE050FD0,
    WHEN_VERY_FAR_NOT_IN_TIME = 0x42864090,
    WHEN_TOO_LATE = (int)NAME_BAD_TIMING,
    WHEN_FAST_BALL = (int)NAME_IS_FAST_BALL,
    WHEN_INSIDE_OUT = (int)NAME_INSIDE_OUT,
    WHEN_DROP_SHOT = (int)NAME_DROP_SHOT,
    WHEN_FORWARD_VOLLEY = NAME_VOLLEY_FORWARD,
    WHEN_GOOD_VOLLEY = 0x28D4D485,
    WHEN_BAD_VOLLEY = (int)0xDE102FEC,
    WHEN_SPECTACULAR = NAME_VOLLEY_SPECTACULAR,
    WHEN_SKILLED = (int)NAME_SKILL_REQUIRED
} When;

typedef struct SuitRule {
    float far, very_far, perfect_from, in_time_from, in_time_to, beside_middle;
} SuitRule; // far: metres a second

typedef struct SuitSight {
    bool is_human, goes_to_net, comes_in, is_slice, is_drop_shot, is_inside_out, is_spectacular, is_return_fast,
        is_ball_fast;           // comes_in: the computer's
    float pace[2];              // needed to where the ball can be met, with it on one side and on the other
    float x, z;                 // his place; x in his own view
    float timing, late, charge; // timing: now; late: as it was when the button was let go
    bool is_perfect, is_planted, is_good_volley;
} SuitSight;

bool suits(When w, const SuitSight *n, const SuitRule *k, bool has_talent);

#endif
