// The ball glows in the colour of the shot it was hit with: green for flat, blue for topspin, yellow for slice.
// Hit with power it has a red ring too, and draws a faint red tail.
#ifndef GAME_GLOW_H
#define GAME_GLOW_H

#include "../math/spot.h"
#include "../swing/press.h"

#include <stdbool.h>

enum { TAIL = 14 }; // ticks

typedef struct Glow {
    Kind kind; // NO_KIND: it does not glow
    bool has_power;
    int count;       // of the places it has been in since
    Spot been[TAIL]; // metres, the newest first
} Glow;

bool glow_open(void); // false: the shader does not work here
void glow_begins(Glow *g, Kind kind, bool has_power);
void glow_ends(Glow *g);
void glow_tick(Glow *g, Spot ball);
void glow_draw(const Glow *g); // after the ball

#endif
