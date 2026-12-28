// A recording: where every bone is at any moment, as curves through the frames that matter.
#ifndef GAME_RECORDING_H
#define GAME_RECORDING_H

#include "bones.h"

typedef struct Recorded {
    bool is_correction; // it is laid over a movement
    float seconds;
    int tracks;
    const short *bone_of; // a track's bone; none: the bone of the same number
    const unsigned char *data;
    bool is_missing; // its data have not arrived yet
    const Spot *path;
    int path_count;
    float path_seconds; // where it carries the player, if it says so

    // Stretches of time, one after the other, each with the curves of all tracks.
    int blocks, block_frames;
    int masks_size;
    float block_seconds, per_second, frame_seconds; // of blocks and of a frame
    const int *block_at;
} Recorded;

extern bool recording_was_missing; // set when one was wanted that is_missing: what was made of it is not to be shown

// Recordings laid over each other by weight.
typedef struct Mixed {
    const Recorded *r;
    float share_of_time, weight, lean;
} Mixed;

void mix_recordings(const Mixed *m, int count, Bones *b);

#endif
