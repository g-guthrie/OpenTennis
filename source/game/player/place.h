// Where the player is, as the animation carries them there.
#ifndef GAME_PLACE_H
#define GAME_PLACE_H

#include "../math/spot.h"
#include "travel.h"

enum { MOST_AHEAD = 256 };

// A place to be brought back to while a clip repeats.
typedef struct Drift {
    Spot home;
    Spot each_tick;
    int ticks_left; // below zero: nothing to do
    bool has_home;
} Drift;

// What is remembered of where the player has to be.
typedef struct Standing {
    Drift drift;
    Spot landing; // where to be at the landing event
} Standing;

// The way of a swing that was fitted to a ball: it is followed exactly.
typedef struct Way {
    uint32_t first_tick, last_tick;
    const Spot *at;
} Way;

typedef struct Place {
    Spot at;
    bool runs;              // the clock went on
    bool lands_next, lands; // is to be steered to the landing; is being steered
    Spot landing_step;      //
} Place;

void move_player(Place *p, Standing *s, uint32_t tick, const Travel *t, const Way *w);

// Where the player will be, and when, as foreseen for the time that one layer is played.
typedef struct WayAhead {
    const Spot *at;
    const float *clock;
    int count;
} WayAhead;

void steer_to_landing(Place *p, const Standing *s, const Timeline *t, const WayAhead *w);

typedef struct Plays {
    int layer, serial;
} Plays; // which layer, and the how manieth it was put on

// After the clip that is played may have changed.
void keep_from_drifting(Place *p, Drift *f, const Timeline *t, Plays was, Plays is);

#endif
