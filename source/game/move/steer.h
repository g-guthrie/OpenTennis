// Where a player is told to go: by the stick, by a button that sends them to a place, or by the computer. A push has a
// heading in the world and a strength from 0 to 1.
#ifndef GAME_STEER_H
#define GAME_STEER_H

#include "../names.h"
#include "../math/spot.h"
#include <stdint.h>

typedef struct Push {
    float heading, strength;
} Push;

typedef enum SteerBy { STEER_STAND, STEER_BY_STICK, STEER_TO_PLACE, STEER_AS_BEFORE } SteerBy;

typedef struct Steer {
    Spot goal;      // of STEER_TO_PLACE
    Spot stick;     // where the stick points in the world, as far as it is pushed
    Push way, body; // where to run, and where the body turns
    Push feet;      // the body's, as far as the court's edges let it (play/acts.h): this one moves the feet
    Push held;      // the last push that was meant
    float left;     // cm to the goal; far, far away without one
    bool sprints;
    float pace;
} Steer;

typedef struct StickAt {
    float right, up;
} StickAt; // -1 to 1, seen by the one who plays

// A player's own view: they look towards +x. Far: the one on the other side, who sees everything turned round.
static inline Spot own_view(Spot s, bool is_far) { return is_far ? (Spot){ -s.x, s.y, -s.z } : s; }

static inline float turned_round(float heading, bool is_far) { return is_far ? within_half_turn(heading + HALF_TURN) : heading; }

// The way a player is about to go, one place a tick, and where a time between two ticks is; past its end it goes straight on.
typedef struct ComingWay {
    Spot now;
    const Spot *at;
    int count;
} ComingWay;

Spot way_at(const ComingWay *w, float tick);
Spot where_it_ends(const ComingWay *w, int ticks); // when the player slows down evenly from now on

void steer(Steer *s, SteerBy by, StickAt stick, bool is_far, Spot place, const ComingWay *way);

// Beside the court for a short while after the serve: no further out than this.
void keep_beside_court(Steer *s, float z, float most_z);
void may_sprint(Steer *s, bool wants, float vigor);              // not when tired out
void turn_body_to(Steer *s, Spot goal, Spot place, bool is_far); // both in the player's own view

// How fast a player has been lately. The older it is the less it counts.
typedef struct Lately {
    int tick;
    Spot place; // when it was looked at last
    float over; // ticks the way is averaged over, in fives
    Spot way, way_average;
    float speed_over, speed, speed_average;
} Lately;

void look_at_speed(Lately *l, int tick, Spot place);

// Which of three groups of behaviour a player follows.
typedef enum LookOrder { TOLD_TO_LOOK_AT_BALL = (int)NAME_LOOK_AT_BALL, TOLD_TO_LOOK_NOWHERE = (int)NAME_LOOK_AT_OFF } LookOrder;

Spot circle(float angle); // of radius 1. x: sine, y: cosine

// The directions a player can run in are sectors. For the first ticks of a push, begun soon after the own side's hit, the
// held direction follows the stick as long as it stays in the same sector, or is let go. After that it stays.
typedef struct Sector {
    float low, high, turned;
    float least, most;
} Sector; // degrees, turned: added to both; strengths

typedef struct Hold {
    int since;
    float starts_within, lasts;
} Hold; // since: -1 before the first push; ticks

void hold_push(Hold *h, Steer *s, const Sector *sectors, int count, int tick, int shot_tick);

#endif
