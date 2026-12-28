// The way of a ball through the air. The air slows it in proportion to its speed, and its spin pulls it one way all along:
//
//     mass * acceleration = force - drag * velocity - (0, mass * gravity, 0)
//
// So its speed goes over, evenly by the second, from the one it has into a steady one at which all these are in balance, and
// where it is after any time can be written down. Centimetres, seconds, kilograms.
#ifndef GAME_ARC_H
#define GAME_ARC_H

#include "../math/spot.h"

typedef struct Arc {
    float seconds; // from the racket to the first bounce
    float drag, mass, gravity;
    Spot force, from, to;
} Arc;

Spot arc_after(const Arc *a, Spot from, Spot speed, float t); // where a ball is that was here, and as fast, so long ago
Spot arc_speed_after(const Arc *a, Spot speed, float t);

// Of the arc between the two ends, when it takes `seconds`.
Spot arc_launch(const Arc *a); // its speed at the racket
float arc_launch_kmh(const Arc *a);
float arc_launch_slows(const Arc *a);  // above 0 while more time makes the launch slower
float arc_top(const Arc *a);           // how high it rises
float arc_height_at_net(const Arc *a); // these two: over the height it lands at

#endif
