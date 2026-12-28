// The ball while the player has it: in the hand, bounced on the ground before a serve, and tossed up to be served.
#ifndef GAME_TOSS_H
#define GAME_TOSS_H

#include "bones.h"
#include "travel.h"

typedef struct TossRules {
    float gravity;
    float falls; // how much of a bounce goes by before the ball is on the ground
    float usual_time;
    Spot in_hand; // seen from the hand's bone
} TossRules;

enum { TICKS_TO_RELEASE = 2, TICKS_TO_HIT = 5, TICKS_TO_BEGIN = 7, TICKS_TO = 8 };

typedef struct HeldBall {
    bool is_given, is_struck; // orders: take the ball; it has been served
    bool is_held, is_tossed;
    Spot from, speed;       // of the toss
    float since;            // the toss, in ticks
    int bone;               // the hand's
                            // the ball is on its way up
    int ticks_to[TICKS_TO]; // -1: not known
    Spot contact;           // where the serve is to meet the ball, before anything is corrected
    uint32_t serve;         // the clip of the toss
} HeldBall;

// The one who holds it.
typedef struct Holder {
    const Timeline *t;
    const TossRules *rules;
    const Ground *ground;
    const Bone *bones;
    const Spot *spots; // of the library: where clips meet the ball
    int stance;
    float side; // -1: left-handed
    Spot at;
    bool is_far;
    const Spot *aim; // where the ball is to be met; none: where the clip meets it
} Holder;

// False: the player has no ball. `place` is where it is.
bool hold_ball(HeldBall *b, const Holder *h, Spot *place);

void empty_hand(HeldBall *b, int hand); // an order to take the ball stands

#endif
