// What a run or a shot costs a player: numbers the choice of a place and of a swing are fed with.
#ifndef GAME_EFFORT_H
#define GAME_EFFORT_H

#include "steer.h"

// How fast a player has been running from one hit to the next, learned as the point goes on. cm a tick.
typedef struct Habit {
    Spot from;
    int since;
    float to_the_ball, back; // while it is on its way to this side, and after this side has hit
    bool has_run;            // faster than half the usual, so it counts
} Habit;

void learn_habit(Habit *h, Spot place, unsigned tick, bool somebody_hits, bool own_side_waits);

typedef struct Haste {
    float distance, speed;
} Haste;

// To be at a place on the ball's path in time: metres a second, along the ground. False: too late already.
bool haste_to(Haste *h, Spot place, bool is_far, Spot goal, int ticks_to_ball, float busy);

// How far and how fast the last shot went, from `from` to where it is met: metres, and metres a second.
Haste shot_pace(Spot from, Spot to, int ticks);

// The stick of the last ticks, newest first: by how much it is pushed further now than it was on average.
float stick_burst(const Push *newest, int count);

#endif
