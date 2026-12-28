// How far, and which way, the recordings carry the player: each holds the path of the hips over the ground.
#ifndef GAME_TRAVEL_H
#define GAME_TRAVEL_H

#include "step.h"

typedef struct Recording {
    int first;
    float length;
} Recording; // where its path starts, and steps in it

typedef struct PathPoint {
    float side, ahead;
} PathPoint;

typedef struct Travel {
    float side, ahead, turn;
} Travel; //

typedef struct Ground {
    const Recording *recordings;
    const PathPoint *path;
    float size;   // of the player
    float mirror; // of the way ahead: -1 for a left-hander
} Ground;

PathPoint travel_between(const Ground *g, int recording, float from, float to);
Travel travel_of_pose(const Ground *g, const Pose *pose);

typedef struct Foreseen {
    float side, ahead;
} Foreseen; // from here

// What is to come, played ahead of time. The layers say how it was left.
typedef struct Ahead {
    Layer *layers;
    int count;
    const Player *who;
    const Pace *pace;
    bool leans;
    const Ground *ground;
} Ahead;

// Where the player is after each of the next frames, up to the last layer's end.
int foresee(const Ahead *a, float now, int most, Foreseen *out, float *clocks);
// The same for so many steps of equal size that end when the clock is at `then`; returns how much faster it has to go.
float foresee_until(const Ahead *a, float now, float then, float first_step, int steps, Foreseen *out);

#endif
