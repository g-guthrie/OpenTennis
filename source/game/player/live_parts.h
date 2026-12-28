// What a player's body is made of; only for the live_*.c files.
#ifndef GAME_LIVE_PARTS_H
#define GAME_LIVE_PARTS_H

#include "live.h"

#include "meet.h"
#include "performer.h"
#include "shelf.h"

enum { MOST_LAYERS = 64, MOST_WAYS = 8, BALL_POINTS = 1024 };

struct LiveStage {
    Tables t;
    Shelf shelf;
    Random dice;
    int *rests;
};

struct Live {
    LiveStage *stage;
    Performer body; // what plays, and where it takes him
    Layer layers[MOST_LAYERS];
    Choosing choosing;
    int stance; // which of the builds he has
    float mirror;

    // where he goes, if nothing comes after each of the layers
    FeetAhead ways[MOST_WAYS];
    int way_count;
    Foreseen steps[MOST_WAYS][MOST_STEPS];
    float clocks[MOST_WAYS][MOST_STEPS];
    float clock_before; // the last tick
    Layer spare[MOST_LAYERS];

    // the swing
    Planner planner;
    Instant ball_points[BALL_POINTS];
    const Clip *swing; // decided on; NULL: none
    int contact;       // the tick it meets the ball
    Reach reach;
    ReachMix mix;
    bool may_frame, was_lowered;

    // the way that is bent to the ball
    bool is_held;
    Spot meets_at;
    int meets_tick;
    Encounter meeting;
    WayToMeeting way;
    Spot way_at[MOST_AHEAD + 2];
    int met_serial; // of the last layer it was bent for
    Spot landing;

    // the ball in his hand
    HeldBall ball;
    Spot ball_at;
    int ball_hand; // the bone; not the hand with the racket

    // the bones
    Skeleton skeleton;
    short hangs_on[MOST_BONES];
    Bones bones;
    Bone own[MOST_BONES], placed[MOST_BONES];
    int bone_state[MOST_BONES];
    Shape shape;
    Spot stretch[MOST_BONES], relative[MOST_BONES], inverse[MOST_BONES];
    Following following;
};

#endif
