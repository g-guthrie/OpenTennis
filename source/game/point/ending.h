// What each player did last in a point: where he met the ball, the shot he struck, and how it ended for him.
#ifndef GAME_ENDING_H
#define GAME_ENDING_H

#include "../flight/fly.h"
#include "../flight/ticks.h"
#include "../names.h"

typedef enum Ending {
    ENDS_FAULT = NAME_FAULT, // out
    ENDS_IN_NET = NAME_IN_NET,
    ENDS_LET = (int)NAME_LET,
    ENDS_MISS = (int)NAME_MISS
} Ending;

typedef struct BallMeeting {
    Spot at;
    int tick;
    bool is;
} BallMeeting;

typedef struct ShotKept {       // a shot as it was struck; it leaves the racket at its tick
    Spot from, lands, over_net; // where the racket met the ball, where it comes down, and the cord where it passes it
    float cord[4];              // what the cord does to a let: up, turn, speed lost, spin lost
    float seconds;
    int land_tick, row; // of the flight; row: of the shot table
    float power, variation, speed;
    bool is_mirrored;
    int mode, fate, kind; // mode: how it will fly; fate: the same, but it tells how far out
    int tick;
    bool is;
} ShotKept;

typedef struct PointEnd {
    int stops_at; // the tick from which nobody plays on
    Ending why;
    bool is;
} PointEnd;

typedef struct PointMemory {
    struct {
        BallMeeting met;
        ShotKept shot;
        PointEnd end;
    } of[2];
} PointMemory;

#endif
