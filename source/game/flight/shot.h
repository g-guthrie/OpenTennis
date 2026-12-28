// A shot as shots.txt describes it, and how long it takes: the ball's contact point and target are given, so its speed, its
// height over the net and all the rest follow from the time it is in the air. That time is searched for by halving.
#ifndef GAME_SHOT_H
#define GAME_SHOT_H

#include "../move/table.h"
#include "arc.h"

// A number of a shot: the same always, or over the distance from contact to target, or over that and the height of the contact.
typedef enum NumberKind { NUMBER_NONE, NUMBER_FIXED, NUMBER_LINE, NUMBER_TABLE } NumberKind;

typedef struct Number {
    NumberKind kind;
    float fixed;
    Line line;
    Table table;
} Number;

typedef enum Goal {
    GOAL_NONE,
    GOAL_SECONDS,
    GOAL_SPEED,
    GOAL_HEIGHT
} Goal; // the speed at the racket, km/h; the height in metres

typedef struct ShotKind {
    Number goal;
    Goal goal_is; // what the shot is to keep to,
    Number other;
    Goal other_is;     // and what it moves towards as the strike loses power
    Number spin[3][2]; // lift, push and side, for the two ends of the variation
    float drag;
    Line speed_lost, spin_lost, rebound, kick; // at the bounce: by lift, by lift, by the angle it comes down at, by side spin
} ShotKind;

typedef struct Spin {
    float lift, side, push;
} Spin; // newtons

Spin spin_of(const ShotKind *k, float contact_height, float variation);
Spot spin_force(Spin s, Spot way, bool is_mirrored);

typedef struct ShotAsk {
    float power, net_height, ball_radius;
    bool by_kind, is_framed; // not by kind: launched at a speed, to cross the net at a height
    float speed, height;     // km/h; of the ball's underside
    float faster;            // by kind: than that; 0.1: a tenth
    float lower;             // and so much nearer to the cord
} ShotAsk;

typedef struct ShotFound {
    float speed, height_at_net; // km/h; of its underside, and before it loses power
} ShotFound;

ShotFound shot_time(Arc *a, int *land_tick, const ShotKind *k, const ShotAsk *ask); // sets a->seconds, a whole number of ticks

// Of speed, height over the net and spin two are given, and the third follows. The arc has its ends, and gets its force and its time.
typedef enum LaunchBy { LAUNCH_AT_HEIGHT, LAUNCH_AT_SPEED, LAUNCH_AT_BOTH } LaunchBy; // the speed, the height, the spin follows

typedef struct LaunchFound {
    float speed, height, lift; // km/h, cm over the ground, newtons
} LaunchFound;

LaunchFound launch_for(Arc *a, LaunchBy by, float kmh, float height, float lift);

ShotFound time_at_speed(Arc *a, int *land_tick, float kmh, float over_net); // slower, if it has to be to pass the net so high

#endif
