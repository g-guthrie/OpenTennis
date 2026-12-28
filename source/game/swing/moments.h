// What the moments of the ball's way are worth to a player (play/judging.c), and the best of them.
#ifndef GAME_MOMENTS_H
#define GAME_MOMENTS_H

#include "../flight/forecast.h"

typedef struct Worths {
    float *worth;
    int count;        // below 0: cannot be hit then
    int best[PHASES]; // of each stretch of the way; -1: none
} Worths;

void forget_worths(Worths *w, int count); // for a new way of the ball
int best_moment(const Worths *w);         // -1: none was ever judged

static inline bool is_moment(int at, int count) { return at >= 0 && at < count; }

#endif
