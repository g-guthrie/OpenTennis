// A player's bones. Each has a place, a turn and a size: its own, seen from the bone it hangs on, and as placed, seen from
// the player. Whichever of the two was changed last is right, and the other is worked out when somebody asks for it.
#ifndef GAME_BONES_H
#define GAME_BONES_H

#include "../math/spot.h"

#include <stdint.h>

typedef struct Turn {
    float x, y, z, w;
} Turn;

typedef struct Bone {
    Spot at;
    Turn turn;
    Spot size;
} Bone;

enum { MOST_BONES = 128 };

enum { OWN_IS_OLD = 1, PLACED_IS_OLD = 2, IS_BELOW = 4 };

typedef struct Skeleton {
    int count;
    short *hangs_on; // -1: on nothing. A bone comes after the one it hangs on
    const Bone *rest;
} Skeleton;

typedef struct Bones {
    const Skeleton *skeleton;
    Bone *own, *placed;
    int *state;               // of each bone
    bool all_placed, all_own; // nothing old in that one
} Bones;

static inline float turn_dot(Turn a, Turn b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }

Turn turn_of(Spot axis, float angle);
Turn turn_mul(Turn a, Turn b);          // b, then a
Turn turn_since(Turn now, Turn before); // before, then this: now
Turn turn_normal(Turn t);
Turn turn_between(Turn a, Turn b, float share); // the short way round
Spot turn_spot(Turn t, Spot p);
Spot bone_point(const Bone *b, Spot p); // a point that is fixed to a bone
Bone bone_on(const Bone *b, const Bone *own);

void bones_to_rest(Bones *b);
Bone *own_bones(Bones *b); // to be laid anew
Bone *own_bones_changed(Bones *b);
Bone *placed_bones_changed(Bones *b);
const Bone *placed_bones(Bones *b);
const Bone *placed_bone(Bones *b, int bone);
Bone *placed_bone_changed(Bones *b, int bone); // what hangs on it comes along

// Bones go by the sum of their name.
uint32_t name_sum(const char *name);
int bone_named(const char *const *names, int count, uint32_t sum); // -1: there is none

#endif
