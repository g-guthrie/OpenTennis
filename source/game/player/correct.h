// What is done to the bones once the clips have laid them: they are mirrored for a left-hander, take the player's own
// proportions, twist the upper body, reach for the ball with the racket, and are lifted out of the ground.
#ifndef GAME_CORRECT_H
#define GAME_CORRECT_H

#include "bones.h"

// What the skeleton's bones are for.
typedef struct Build {
    const int *mirror; // the bone on the other side
    const Turn *mirror_signs;
    const int *sideways;
    int sideways_count; // bones whose place is mirrored as well
    int back[3];        // hips first
    int hand_left, hand_right, racket;
} Build;

// How a player differs from the skeleton.
typedef struct Shape {
    const Spot *stretch, *size;
} Shape;

// The hand follows a spot, as it does for the toss.
typedef struct Follow {
    bool is_on;
    Spot grip;     // where on the hand's bone
    float widest;  // how far off its rest it may turn
    float in, out; // how fast it begins and ends, a tick
    float steady;  // the share of the turn before that is kept
    int bone, rest_on;
} Follow;

typedef struct Following {
    Spot target;
    Turn turn;
    float share;
    bool is_active;
} Following;

typedef struct Correct {
    const Build *build;
    const Shape *shape;
    const Follow *follow;
    Following *following;
    bool is_left;
    float facing_off, twist; // the body is this far off its way; how much of it the back takes up
    Spot place;
    int hips, feet[2];
    float ground, most_lift;
} Correct;

void correct_bones(const Correct *c, Skeleton *s, Bones *b);

typedef struct Aim {
    Spot axis, grip, rest;
    float widest;
} Aim;

#endif
