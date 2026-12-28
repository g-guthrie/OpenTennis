// A clip that brings the player to a spot: a last step after which they stand where they want to hit the ball from, or a swing
// at a ball that nobody can reach. Every fifth of the coming ticks is tried as the moment to go over into every clip that may
// follow what plays, and the one that comes nearest wins.
#ifndef GAME_PLANT_H
#define GAME_PLANT_H

#include "ahead.h"
#include "../math/spot.h"

typedef struct NextStep {
    Choice clips;
    int door;
} NextStep; // which clips, and the door they are entered by

typedef struct StepsAfter {
    uint32_t name;
    const NextStep *next;
    int count;
} StepsAfter; // after clips of this name

typedef struct StepList {
    const StepsAfter *after;
    int count;
} StepList;

typedef struct PlantWish {
    Spot target;            // in the player's own view
    float latest, earliest; // ticks from now, neither included
    float off_x, off_z;     // how far beside it will do; a last step that goes far may miss by more
} PlantWish;

typedef struct Planted {
    const Clip *clip;        // NULL: none
    int layer;               // of what it follows
    float leave, enter, off; // phases of the old and the new clip; cm, squared
    int tick;                // when the player stands, or the racket is there
} Planted;

typedef struct PlantView {
    const FeetAhead *ways;
    int most_ways;
    Spot now;
    int tick;
    const Spot *spots;
    int stance; // where swings meet the ball
    const Ground *ground;
    float mirror;
} PlantView;

bool find_planted(Choosing *c, const StepList *list, const PlantWish *w, const PlantView *with, Planted *out);

#endif
