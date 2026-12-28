// Where a player aims while the shot is on its way: the stick is gathered from the press to the hit.
#ifndef GAME_AIM_H
#define GAME_AIM_H

#include "../math/spot.h"
#include "../move/table.h"
#include <stdbool.h>

typedef struct Stick {
    float across, along;
} Stick; // the stick as the player holds it, -1..1

typedef struct Aiming {
    Stick now, last; // last: the last one that was no rest position
    Spot way, sum;
    float count;    // way: the stick on the court; sum, count: over all ticks since it began
    float strength; // of the mean; pushed: how far the stick is out now
} Aiming;

void begin_aim(Aiming *a);
void aim(Aiming *a, Stick on_court, bool is_human); // every tick; on_court: as the movement reads it

// What the shot is aimed with, seen along the court. False: with nothing.
bool aimed_with(Stick *out, const Aiming *a, bool serves, bool is_far); // placed: a target of its own

// The other side's server comes to the net by the side the ball goes to.
// speed: cm a second; cone: degrees; room: of the shot's two, by the side of the court the server stands on
bool passes_server(Spot server, Spot speed, float fast, float cone, float room);

// Where the hitter stands, a target can be too near, too far, or too wide for the swing: this is what he can reach.
typedef struct Reachable {
    float nearest, farthest, from, to;
} Reachable; // cm; degrees, between which the ball can leave

Spot nearest_target(Spot target, Spot from, const Reachable *r); // all in his own view

// A shot that would pass near the opponent goes wider than aimed. False: it does not.
// opponent: as the hitter sees him; room: cm to leave beside one at his base line, and beside one at the net; more: how much wider, only given when true.
void aim_past(Spot *target, Spot from, Spot opponent, const float room[2]);

#endif
