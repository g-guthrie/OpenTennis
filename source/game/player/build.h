// How a player is built: the proportions of the bones, and which of the two skeletons is used.
#ifndef GAME_BUILD_H
#define GAME_BUILD_H

#include "correct.h"

typedef struct BoneScale {
    int bone;
    float by;
    bool with_next;
} BoneScale; // with_next: the bones that hang on it as well

typedef struct BoneStretch {
    int bone;
    Spot by;
} BoneStretch; // the player's own, on top

// The proportions of somebody this tall (in cm); they do for others up to `tallest`.
typedef struct Figure {
    const BoneScale *scale;
    int count;
    int height, tallest;
    float size;
} Figure;

enum { MOST_SCALES = 64 };

typedef struct Proportions {
    float size;                         // of the whole body: 1 as recorded
    Spot *stretch, *relative, *inverse; // of each bone: as it is, seen from the one it hangs on, and to take it off again
} Proportions;

typedef struct BodyAsked {
    const short *hangs_on;
    int bones;
    const Figure *figure; // in order of height
    int figures, height;  // height: his, cm
    BoneStretch own;      // on top
} BodyAsked;

// Makes his proportions. Returns which of the figures he is.
int build_body(Proportions *p, const BodyAsked *a, const Build *b);

#endif
