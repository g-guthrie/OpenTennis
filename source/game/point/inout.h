// The lines: which part of the court counts, how far inside it a ball is, how a ball that is to go out is put past a line,
// and whether a player can place the ball out at all. Centimetres; the half the ball flies to has x from 0 upwards.
#ifndef GAME_INOUT_H
#define GAME_INOUT_H

#include "../player/body.h"

typedef struct Lines {
    float x_most, z_least, z_most;
} Lines;

typedef enum LinesFor {
    LINES_SINGLES,
    LINES_FIRST_COURT,
    LINES_SECOND_COURT
} LinesFor; // the last two: where a serve has to land

Lines lines_for(LinesFor what, float ball_radius); // a ball that touches the line is in
float inside_by(Spot s, const Lines *l);           // cm to the nearest line, below 0 outside
Spot put_out(Spot s, const Lines *l);              // just past the nearest line, unless it is out by more than that

// Where a player's shot can come down from where they stand: between two distances (cm) and two angles (degrees from straight ahead).
typedef struct Fan {
    float distance, other_distance;
    float from, to;
} Fan;

bool within_fan(const Fan *f, Spot from, Spot to, bool is_far);

typedef struct OutRule {
    bool may_stay_in, may_go_out;
} OutRule; // the first false: this shot can only go out

OutRule out_rule(const Fan *f, Spot from, bool is_far, bool is_serve, const Lines *l);

// A shot that is in lands a bit shorter than aimed for. The line it flies along, seen from above, is needed to keep it in the lines.
Spot fall_short(Spot target, Spot ball, float by, bool is_far, Ray *line);

// Four corners of where a shot may be aimed: near left, near right, far left, far right. A target outside is moved along the
// line of the shot to the edge it is past.
typedef struct Quad {
    Spot at[4];
} Quad;

Spot keep_in_quad(Spot target, const Ray *line, const Quad *q);

#endif
