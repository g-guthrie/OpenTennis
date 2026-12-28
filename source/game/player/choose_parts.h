// Between the files that choose a clip; nobody else needs it.
#ifndef GAME_CHOOSE_PARTS_H
#define GAME_CHOOSE_PARTS_H

#include "choose.h"
#include "../names.h"

enum { ANY_LAYER = -1, ASK_LAST_STEP = NAME_IN_POSITIONING };

// What was asked for, by whom, and what the clip is picked from.
typedef struct Wanted {
    uint32_t request;
    int choice;
    uint32_t set, group;
    const Asked *by;
} Wanted;

static inline Wanted wanted_from(uint32_t request, int choice, const Choice *from, const Asked *by)
{
    return (Wanted){ request, choice, from->set, from->group, by };
}

static inline Wanted wanted_itself(uint32_t name, const Asked *by) { return (Wanted){ name, 0, name, name, by }; } // from no list

// choose.c: the lists
void note_facts(Choosing *c);
bool clip_fits(const Choosing *c, const Condition *is, const Clip *clip);
const ClipSet *find_set(const Choosing *c, uint32_t name);
void add_group(const Choosing *c, const ClipGroup *g, const Condition *when, ClipList *out);
void add_clips_of(const Choosing *c, const Choice *from, const Condition *when, ClipList *out);

// ways.c: how one clip goes over into another
// From that layer, or from ANY_LAYER; false: there is no way
bool start_by_way(Choosing *c, const Clip *clip, const Wanted *w, int layer);
void start_anyway(Choosing *c, const Clip *clip, const Wanted *w);
void give_reason(Choosing *c, const Wanted *w, const PairRule *r); // to the newest layer. r: the rule that let it in, or NULL
void drop_above(Choosing *c, int layer);

// react.c: after a point
void react(Choosing *c, const Asked *by);

#endif
