// Looking ahead: where the clips that are lined up will carry the player, and how long until something in them.
#ifndef GAME_AHEAD_H
#define GAME_AHEAD_H

#include "choose.h"
#include "travel.h"

enum { MOST_STEPS = 64, NO_FRAMES = -1 };

// The way the feet go, tick by tick, and what the clock says at each.
typedef struct FeetAhead {
    Foreseen *at;
    float *clocks;
    int count, most;
} FeetAhead;

// ways[i]: if nothing came after layer i. Tried out on a copy of the timeline (`spare`, room for as many layers), so nothing
// that plays is touched. Returns how many there are.
int ways_ahead(const Timeline *t, const Ahead *with, Layer *spare, FeetAhead *ways, int most);

int frames_to_last_door(const Timeline *t); // of a swing that was asked for
// A swing with two doors is left by the second.
float frames_to_leave(const Timeline *t);    // of the swing that plays or comes; 0: nothing to wait for
int frames_to_leave_last(const Timeline *t); // of the newest such swing; NO_FRAMES: it is over, or none

// ---- tags ----

typedef struct TagGroup {
    uint32_t name;
    const uint32_t *tags;
    int count;
} TagGroup; // one word of a clip's bits each

bool find_tag(const TagGroup *groups, int count, uint32_t group, uint32_t tag, Tag *out);

#endif
