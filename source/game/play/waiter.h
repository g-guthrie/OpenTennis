// A player who is not after a ball: he goes to where he wants to wait for the next one, gets his breath back and gets ready.
#ifndef GAME_WAITER_H
#define GAME_WAITER_H

#include "../flight/forecast.h"
#include "../move/between.h"
#include "../point/ready.h"
#include "mover.h"

// What he does before the other one hits: nothing (NAME_NO), or this.
enum { WAITS_FOR_HIT = 0x4DAA7349 };

typedef struct WaitRules { // (tuning.txt)
    ReadyRules ready;
    int beside_ticks;
    float beside_most; // after the serve nobody goes further out than this, cm, for so many ticks
    float breath_back; // each tick
} WaitRules;

typedef struct Waiter {
    bool may_split;     // the clip he is in lets him
    int other_meets_at; // the tick the other one will best meet the ball
    Ready ready;
    bool has_begun;
    int seen_at;
    LookOrder look_order;
    float breath, legs; // legs: how fast they go beside what the run asks for
    float most_breath;  // and what it grows to
} Waiter;

void wait_begins(Competitor *p);
void wait_tick(Competitor *p, bool keeps_split_step); // keeps_split_step: the original stops him when the other one hits
void wait_ends(Competitor *p);
void waits_anew(Competitor *p); // he has just hit

void steer_by_state(Competitor *p); // by the stick, or on to where he wants to be

#endif
