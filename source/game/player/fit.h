// Where a way out of what plays and a way into a swing come close enough to go over from the one to the other.
#ifndef GAME_FIT_H
#define GAME_FIT_H

#include "plan.h"

typedef struct Limits {
    float x_low, x_high, z_low, z_high;
} Limits; // how far beside the ideal spot is good enough

typedef struct Match {
    float out_share, in_share, score;
    float ball_tick; // since the way in's piece of the ball's flight began
} Match;

// latest: the last that is near enough, else the nearest. False: they never come near enough.
bool ways_fit(const WayOut *o, const WayIn *w, Limits l, bool latest, Match *m);

#endif
