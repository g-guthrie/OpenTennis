// Between two shots a player gets ready for the next one: at the baseline, or on the way to the net.
#ifndef GAME_BETWEEN_H
#define GAME_BETWEEN_H

#include "steer.h"

typedef enum ReadyTo { READY_AS_STEERED, READY_AT_BASELINE, READY_AT_NET } ReadyTo; // doubles have four more

typedef struct Box {
    float x_most, z_most, x_least, z_least;
} Box;

static inline bool is_inside(const Box *b, Spot s)
{
    return s.x < b->x_most && s.z < b->z_most && s.x > b->x_least && s.z > b->z_least;
}

typedef struct ReadyRules { // lengths in cm, angles in degrees, times in ticks
    Box baseline;           // from here pushing towards the net is enough to go there
    float arrived;          // this near to the place is there
    float to_net;           // the stick points at the net when it is no further off
    float net;              // no further from the net than this is at the net
    float between_calls;    // before another behaviour is asked for
    unsigned too_late;      // the ball is hit so soon that nobody sets off any more
    // when a player stops to be ready for the other one's shot
    Box split;
    float split_heading, split_speed, split_way;
    int split_first, split_last;
} ReadyRules;

typedef struct Ready {
    Spot net, baseline; // the places, in the player's own view
    bool is_chosen;     // the places for this shot are known
    ReadyTo to;
    int called, called_at; // the behaviour asked for last, and when
    bool has_arrived;
} Ready;

// The places for a shot. At a serve they are fixed; else they come from where the other one hits, in that one's view of the court.
void ready_for_shot(Ready *r, Spot net, Spot baseline, bool hitter_is_far);

typedef struct ReadyNow {
    Spot place;
    bool is_far;
    float stick;  // where the stick points, in the player's own view
    bool hurries; // the button for it is held
    bool other_hits;
    int tick, hit_tick; // somebody is about to hit, and when
} ReadyNow;

// Who plays decides with the stick.
void ready_by_stick(Ready *r, const ReadyRules *k, const Steer *s, const ReadyNow *n);

// Which behaviour the animation is to follow from now on: 0 none in particular, 2 a rush to the net. -1: no change.
int ready_call(Ready *r, const ReadyRules *k, float x, int tick);
bool is_at_net(const ReadyRules *k, float x);

typedef struct WaitHabit { // of the computer
    bool to_net;           // else to the baseline
    bool hurries;
    float starts_after; // ticks
} WaitHabit;

float speed_to(Spot place, Spot goal, int ticks); // m/s, to be there in time

typedef struct Waiting {
    bool own_side_hits, swings;
    Spot place;
    bool is_far;
    SteerBy was;
} Waiting;

// Where the computer goes, and that it stands when it is there.
SteerBy ready_steer(Ready *r, Steer *s, const ReadyRules *k, const Waiting *n);

// The other one is about to hit: stop and be ready.
typedef struct SplitNow {
    Spot place;
    bool is_far, is_allowed;
    float hit_in;
    const Lately *lately;
} SplitNow;

bool is_split_step(const Ready *r, const ReadyRules *k, const Steer *s, const SplitNow *n);

#endif
