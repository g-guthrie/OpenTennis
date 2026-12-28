// Where a player stands when the ball is met, and how they get there: once a swing has begun, its way over the ground is bent
// a little, so that the racket comes to the ball.
#ifndef GAME_MEET_H
#define GAME_MEET_H

#include "ahead.h"
#include "reach.h"

typedef struct Encounter {
    Spot ball;   // where it will be, seen from the player's end
    Spot middle; // of the racket's strings, when they are where the swing was recorded
    Spot along;  // the way the racket points
    Spot stand;  // where the player has to be for it, on the ground
    int tick;
    float clock; // the swing's own, at the contact
} Encounter;

// `spots`: where swings meet the ball and which way the racket points then, from the feet; `racket`: the place of the latter.
Encounter where_to_meet(
    const Clip *clip, const Spot *spots, int stance, int racket, float mirror, Spot ball, bool is_far, int tick);

typedef struct WayToMeeting {
    Spot *at;
    int count, first_tick;
    float speed_up;
} WayToMeeting;

// Foresees the way to the contact, one place a tick from now on (at most MOST_AHEAD).
void foresee_meeting(const Timeline *t, const Ahead *with, Encounter *m, Spot now, int tick, WayToMeeting *way);

typedef struct SwingLimits {
    const ReachRoom *room;
    const Spot *fixed; // what the swing can reach: a room, or just this spot, or nobody knows
    bool is_calm;      // it bends its way less
    bool jumps, may_frame;
    float ceiling; // may_frame: a poor swing, which may meet the ball with the frame
    float mirror;
} SwingLimits;

// Spreads what is missing over the way. A little is left to the arm. True: the ball was too high for a poor swing, and is met
// lower: off the frame, unless the timing is right.
bool bend_way(const Encounter *m, const SwingLimits *l, WayToMeeting *way, ReachMix *mix);

bool is_calm_swing(const Library *lib, const Clip *clip);

#endif
