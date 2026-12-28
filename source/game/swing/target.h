// Where the ball is sent: the shot's tables of targets, and the spot the stick picks in them.
//
// Every kind of shot has four quads for each place it can be hit from, one around the other: a small one in the middle of
// the court, one further out, one along the lines and one outside them. How well the ball is struck picks a quad between
// two of them, and the direction of the stick a spot on its edge. Centimetres, seen by the hitter, who stands where x < 0.
#ifndef GAME_TARGET_H
#define GAME_TARGET_H

#include "aim.h"
#include "../point/inout.h"

typedef struct Targets {
    Quad edge;
    Spot middle;
} Targets; // middle: with the stick at rest

typedef struct TargetRings {
    Quad ring[4];
    Spot middle;
} TargetRings; // for how well it is struck: 0, 0.5, 1 (the lines) and 2 (outside)

typedef struct TargetTable {                    // written for a hitter on his right half
    TargetRings net, net_wide, back, back_wide; // hit at the net or at the baseline, from the middle or from the side
    float net_at, back_at, middle_at, wide_at;  // distances: from the net, and from the middle of the court
} TargetTable;

Targets targets_from(const TargetTable *t, Spot from, bool is_left, float quality);
bool on_left_half(Spot from);
Spot target_of(const Targets *t, Stick s); // s is not at rest

#endif
