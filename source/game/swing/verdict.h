// Whether a shot is going to be in, out, into the net or a let is settled before the ball is hit, by a roll of the dice
// against the chances the shot rules gave; then its target is put where that holds.
#ifndef GAME_VERDICT_H
#define GAME_VERDICT_H

#include "../move/dice.h"
#include "../point/inout.h"

typedef enum Verdict { SHOT_IN, SHOT_OUT, SHOT_OUT_FAR, SHOT_OUT_WILD, SHOT_NET, SHOT_LET } Verdict;

typedef struct OutRoom {
    float near_lines, near_net, far_lines, far_net;
} OutRoom; // cm past the lines that still count as out, and what the far ones add

Verdict how_far_out(Spot target, const Lines *l, const OutRoom *room);

typedef struct Chances {
    float out, let, net; // 0 to 1; net: how many of those that miss go into the net
    bool can_hit_net;    // not when the point is over, or when the game goes without
} Chances;

typedef struct Shooter {
    Spot from; // where the racket meets the ball, in the world
    bool is_far, is_serve;
} Shooter;

// in, out, net or let
Verdict roll_verdict(Spot target, const Shooter *by, const Chances *c, const Lines *l, const Fan *f, Random *dice);

bool is_past_lines(Spot target, const Lines *l);
Spot put_in(Spot target, const Lines *l);
float off_the_net(float x);

// A target outside that the racket cannot send the ball to: over the line nearest to where he aimed, or in when none is near.
Verdict keep_out(Spot *out, Spot aimed, const Shooter *by, const Lines *l, const Fan *f, Random *dice);

#endif
