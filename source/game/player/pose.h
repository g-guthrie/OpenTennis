// From the list of what is played this tick to bones, and how far that carries the player.
#ifndef GAME_POSE_H
#define GAME_POSE_H

#include "recording.h"
#include "travel.h"

// A recording is packed in one piece, or in two that part at `split` (0: one).
typedef struct Packed {
    const Recorded *first, *rest;
    float split;
} Packed;

void lay_pose(const Pose *p, const Packed *recordings, Bones *body);
// Recordings that are not in the library's sets may bring a path of their own. Here nothing is weighed: all paths add up.
Travel travel_of_streamed(const Ground *g, const Packed *recordings, const Pose *pose);

#endif
