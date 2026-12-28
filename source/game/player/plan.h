// A swing fitted to the ball: how to go over from what plays now into a swing so that the racket is where the ball will be.
//
// Two lists are laid side by side. The ways out say where the player will be, and when, if they leave what plays now by one
// door or another. The ways in say, for each swing that is allowed and each piece of the ball's flight at a height the swing
// can meet, where they would have to start it. A way out and a way in that come close enough make a plan. Everything is a
// line from one moment to another: a spot on the court, and the tick at which it holds.
#ifndef GAME_PLAN_H
#define GAME_PLAN_H

#include "ahead.h"
#include "choose.h"
#include "leg.h"

// What a swing covers, and how far from its ideal it still meets the ball.
typedef struct SwingRoom {
    const Leg *legs; // from a door to the ball: one for each part of each door
    const uint8_t *first_of_door;
    float above, below; // how much higher and lower the ball may be
    float x_most, x_least, z_most, z_least;
} SwingRoom;

// ---- which swings are wanted ----

// Swings are sorted by a row of questions ("forehand or backhand?", "which style?"), a tree with a level for each.
enum { MOST_ANSWERS = 31, SWING_QUESTIONS = 7 };

typedef struct Question {
    const uint32_t *answers;
    int count;
} Question;

typedef struct SwingNode {
    uint32_t answers;
    int first, last;
} SwingNode; // below it; on the last level: places in `clips`

typedef struct SwingTree {
    Question questions[SWING_QUESTIONS];
    const SwingNode *nodes;
    int first, last;
    const uint16_t *clips;
} SwingTree;

typedef struct SwingWish {
    uint32_t kind, backhand, style, man_or_woman; // backhand: with one hand or two
    uint32_t only;                                // this swing and no other; 0: any
    bool is_clay, is_left;
    float beside, edge; // where across the court the player is, in his own view, and from where on that is far out
} SwingWish;

// ---- the ball ----

typedef struct BallArc {
    const Instant *at;
    int count;
} BallArc; // it only rises, or only falls

enum { MOST_ARCS = 8 };

typedef struct BallArcs {
    BallArc arcs[MOST_ARCS];
    int count;
    bool falls_first, is_far; // is_far: on the other side of the net
    int bounces[2];           // the ticks; nobody hits it in those
} BallArcs;

// ---- the planner ----

enum { MOST_WAYS_OUT = 256, MOST_WAYS_IN = 4096, MOST_SWINGS = 2048 };

typedef struct WayOut {
    const Door *door;
    float phase[2], clock[2];    // from and to
    int layer, door_index, part; // part of the step the door stands in
    Leg leg, box;
} WayOut;

typedef struct WayIn {
    int clip;
    const Door *door;
    int door_index, part;
    Leg leg, ball, box;
} WayIn;

typedef struct SwingMasks {
    uint32_t yes[SWING_QUESTIONS], no[SWING_QUESTIONS];
} SwingMasks; // a bit for each answer. Where nothing is a yes, all will do

typedef struct Planner {
    // the player
    const struct Tables *tables;
    const Timeline *t;
    const uint32_t *tick;
    const FeetAhead *ahead; // one for each layer
    int most_ahead;
    const Spot *place;
    int stance; // where swings meet the ball
    float size, mirror;
    bool is_left;

    SwingWish wish;
    BallArcs ball;

    // the swings that are wanted
    SwingMasks masks;
    int clips[MOST_SWINGS], clip_count;

    WayOut out[MOST_WAYS_OUT];
    int out_count, out_tick; // the tick they are of

    WayIn in[MOST_WAYS_IN];
    int in_count;

    struct {
        int first, last;
    } in_of[MOST_SWINGS]; // by clip; first -1: not worked out
} Planner;

typedef struct SwingPlan {
    PlannedChange change; // its clip NULL: nothing is decided
    int contact;          // the tick
} SwingPlan;

void forget_plans(Planner *p); // the ball is another one, or the player stands elsewhere
void list_swings(Planner *p);  // that are wanted, with the ways into them

// Plans a swing: the nearest one, which is decided on at once, or the latest that is near enough, which is decided on when it is
// to begin within so many ticks. Returns in how many ticks it begins, 0 when it is decided on, -1 when there is none.
int plan_swing(Planner *p, bool latest, int within, bool only_looks, SwingPlan *out);

#endif
