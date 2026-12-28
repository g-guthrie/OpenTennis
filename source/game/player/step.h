// How far the clock goes in a tick, by what is being played.
#ifndef GAME_STEP_H
#define GAME_STEP_H

#include "../names.h"
#include "motion.h"

enum {
    FAMILY_LEAN_NONE = NAME_PAM__SWING_ANIMATION__ANIMATION_DB__ROT_Y_NONE,
    FAMILY_TURNING_JOG = NAME_PAM__SWING_ANIMATION__ANIMATION_DB__ROT_Y_JOG_TYPE,
    EVENT_RACKET = NAME_EVENT_RACKET
};

// What the game has to say about how fast this player's clips go.
typedef struct Pace {
    float freshness;      // 0 to 1
    float follow_through; // after the ball has been hit
    float rush, other;    //
} Pace;

// How the walk through the layers stands: what the newer ones left to the older, the frames so far, and how much faster
// an older layer has to go so that it is through when the newer one has faded in.
typedef struct Walk {
    float left, frames, faster;
    const Player *who;
    const Pace *pace;
    bool leans;
} Walk;

void lean(Layer *l, bool is_replay, float now);
float play_timeline(Layer *layers, int count, const Player *who, const Pace *pace, bool leans, const float span[2]);

#endif
