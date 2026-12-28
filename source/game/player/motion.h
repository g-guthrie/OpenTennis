// What a clip's movement is made of. The simplest is one recording; others mix two or more by a number, or are the same
// movement recorded once for each of five kinds of player, or a swing with corrections for where the ball is met.
#ifndef GAME_MOTION_H
#define GAME_MOTION_H

#include "timeline.h"

enum { NO_RECORDING = -1, STANCES = 5, REACHES = 4 };

typedef enum MotionKind { MOTION_RECORDING, MOTION_REACH, MOTION_PAIR, MOTION_RANGE, MOTION_BY_STANCE } MotionKind;

typedef struct Motion Motion;

// Where in the recording (0 to 1) a part of the clip lies, and how fast the clock goes in it.
typedef struct Part {
    float from, per_frame, rate;
} Part;

typedef struct RangeEntry {
    const Motion *motion;
    float at;
} RangeEntry;

struct Motion {
    MotionKind kind;
    int recording;
    const Part *parts;         // a recording has one for each part of the clip, a reach one
    const Motion *of[STANCES]; // a pair: two
    const RangeEntry *range;
    int count;    // of its parts, or of its range, from the lowest to the highest
    int mixed_by; // index into Mix
    int meets;    // a reach: where it meets the ball, by stance
};

// A swing with the corrections picked for this ball.
typedef struct Reach {
    bool is_picked;
    const Motion *motion;
    int recording[REACHES];
    float share[REACHES];
    int base;
    float met, from, to; // the corrections come in up to where the ball is met, and go again
} Reach;

// Recordings to be laid over each other for this tick's pose.
typedef struct Playing {
    int recording;
    float share, lean, from, to;
} Playing;

typedef struct Pose {
    Playing playing[256];
    int count;
} Pose;

// What it takes to play a motion.
typedef struct Player {
    int stance;
    bool is_replay;
    const Reach *reach;
    Pose *pose;
} Player;

typedef struct Rate {
    float sum, share;
} Rate; // clip +0, +4

void play_recording(Pose *p, int recording, float share, float lean, const float span[2]);
void play_clip(Layer *l, const Player *who, Rate *rate, const float span[2]);

#endif
