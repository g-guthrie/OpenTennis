// Where the body is in the end: what the animation says, kept inside the court's edges and away from the partner.
#ifndef GAME_BODY_H
#define GAME_BODY_H

#include "correct.h"
#include "place.h"
#include "../names.h"

// ---- edges ----

typedef struct Ray {
    Spot from, way;
} Ray; // way: of length 1

// Where two lines on the ground cross, and how far along each that is. False: they never do.
bool rays_cross(const Ray *a, const Ray *b, Spot *at, float *along_a, float *along_b);

// An area to stay in, corner after corner. From the other end it is seen in a mirror. There are always two, one around the
// other: a player turns along the inner one and never gets past the outer one.
typedef struct Fence {
    const Spot *corner;
    int count;
    bool is_mirrored;
} Fence;

void keep_inside(const Fence *f, Spot *at);

// ---- the way a player wants to go, before an edge ----

typedef struct Steering {
    float heading, speed;
} Steering; // speed: 0 to 1

// f: the inner one. is_on_line: before a serve he goes along the line and nowhere else
Steering steer_inside(const Fence *f, bool is_on_line, Spot at, Steering wish);

// ---- where the head turns to ----

typedef enum LookAt { LOOK_ELSEWHERE, LOOK_NOWHERE, LOOK_AT_BALL, LOOK_AT_OTHERS } LookAt;

typedef struct Sight {
    LookAt look;
    Spot ball;
    Spot others[2];
    bool faces_back;
} Sight; // others: each in their own view

void look_at(const Sight *s, Spot place, Following *f);

#endif
