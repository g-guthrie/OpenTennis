// How one recorded swing reaches a ball that is not quite where it was hit when it was recorded.
//
// The same swing was recorded for many places of the ball. Four neighbouring places are the corners of a block, and the
// blocks fill the room the swing can reach. A ball inside a block is met by a mixture of the four recordings at its corners;
// one outside of all of them is met at the nearest spot of the outer faces.
#ifndef GAME_REACH_H
#define GAME_REACH_H

#include "../math/spot.h"
#include "motion.h"

typedef struct ReachCorner {
    int recording, spot;
} ReachCorner;

typedef struct ReachBlock {
    ReachCorner corner[REACHES];
} ReachBlock;

typedef struct ReachFace {
    int spot[3];
    int block;
} ReachFace; // an outer face, and the block behind it

typedef struct ReachRoom {
    const ReachBlock *blocks;
    int block_count;
    const ReachFace *faces;
    int face_count;
    const Spot *spots; // where the ball was, seen from the player
    int base;          // the recording for the middle
} ReachRoom;

// What to mix.
typedef struct ReachMix {
    int recording[REACHES];
    float share[REACHES];
} ReachMix;

void mix_for(const ReachRoom *r, Spot at, ReachMix *mix);
Spot nearest_reach(const ReachRoom *r, Spot at); // the spot itself, when the swing can reach it

#endif
