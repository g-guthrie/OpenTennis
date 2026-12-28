// Between two shots, and at the start of a point: what is measured of the ball that comes, what is forgotten of the shot before,
// and who may set off when. Doubles is left out.
#ifndef GAME_READY_H
#define GAME_READY_H

#include "../names.h"
#include "../flight/forecast.h"
#include "../move/dice.h"
#include "../move/planner.h"
#include "../player/body.h"

// ---- where the ball goes, seen from a player ----

// From its bounce to the last known place; from, to: when nothing is known
Ray way_of_coming_ball(const Forecast *f, Spot from, Spot to);

typedef struct WayAside {
    float off;    // how far the way goes past the body
    float beside; // to which side it crosses
} WayAside;

WayAside measure_way(const Ray *line, Spot place, bool is_far); // place in the world

// ---- the start of a run for the ball, and of a point ----

float ticks_until_past(const Forecast *f, float x, int now); // until the ball is level with x; -1: no ball is known

#endif
