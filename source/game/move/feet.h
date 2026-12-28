// Which way the feet go. A behaviour can be played in several ways ("steps to the left", "run ahead"), each for the pushes of one
// sector. The feet stay with a way until another one was asked for long enough. Headings are seen from where the player faces.
#ifndef GAME_FEET_H
#define GAME_FEET_H

#include "steer.h"

typedef struct FeetWay {
    Sector enter, stay, plays; // the pushes that choose it, those that keep it, and what its clips can do
    int ticks;                 // for so many ticks it must have been asked for before it takes over
    int ticks_from_near;       // the same, from one of the ways beside it
    uint32_t near;             // which those are, a bit for each
} FeetWay;

typedef struct FeetWays {
    const FeetWay *way;
    int count;
} FeetWays;

enum { MOST_FEET_WAYS = 32 };

typedef struct Feet {
    const FeetWays *ways;
    const FeetWay *chosen;           // plays: the one the four numbers below are for
    float heading, middle, strength; // as asked for, within what the clips can do
    int asked[MOST_FEET_WAYS];
    Push push;
} Feet;

void feet_begin(Feet *f, const FeetWays *ways);
void feet_follow(Feet *f, Push push, bool anew);

#endif
