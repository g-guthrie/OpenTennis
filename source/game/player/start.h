// Starting a clip over the one that plays: where the one is left, where the other is entered, and how long the change takes.
#ifndef GAME_START_H
#define GAME_START_H

#include "motion.h"

// Part of a step: between these phases of the clip the feet go through this much of their cycle (0 to 1).
typedef struct CyclePart {
    float from, to, at_from, at_to;
} CyclePart;

// A stretch of a clip where another can take over, or where it can take over from another.
typedef struct Door {
    const CyclePart *cycle;
    int cycle_count;
    bool has_cycle; // the feet have to agree
    const CyclePart *steps;
    int steps_count;      // the same over the whole length of the door
    uint32_t feet, hands; // each one a set of bits: two doors fit when they share one (+8, +C)
    float from, length;
    float cycle_at; // where the feet are at the end of it, when they do not say
    float last;
    float best; // to begin the change at
    bool lets_in, lets_out;
} Door;

static inline float door_end(const Door *d) { return d->from + d->length; }

typedef struct ClassRange {
    uint32_t name;
    int first, count;
} ClassRange;

uint32_t clip_class(const Clip *c);

// How many frames a change may take: as a rule, and into or out of a clip that has no doors for it.
typedef struct ChangeRules {
    float most, loose;
} ChangeRules;

// Where a swing meets the ball, one for each stance.
typedef struct ReachInfo {
    int base;
    float met, from, to, ceiling;
} ReachInfo; // ceiling: a ball higher than this is out of its reach

typedef struct Starting {
    Timeline *t; // with room for one more
    int next_serial;
    const ChangeRules *rules;
    Reach *reach;
    const ReachInfo *infos;
    int stance;
    bool to_contact;   // changes into a swing end before the ball is met
    float cuts_stroke; // the same of any other stroke. The new game's
    float cuts_volley; // so much of a volley's follow-through is left out before the feet may go, 0 to 1
} Starting;

Layer *newest_layer(const Timeline *t);

// A change that has been worked out already: which clip, over which layer, and where the one is left and the other entered.
typedef struct PlannedChange {
    const Clip *clip;
    int layer, out_door, in_door;
    float leave, enter; // phases
} PlannedChange;

// Where one clip is left and the next is entered: a door of each.
typedef struct Passage {
    const Door *out, *in;
} Passage;

typedef enum PassHow {
    PASS_USUAL = 0,
    PASS_AT_ONCE = 1,    // as soon as the door is open, not only from its best moment on
    PASS_TO_THE_END = 2, // enter so late that the change ends with the door
    PASS_AFTER_SWING = 4 // a swing may be left sooner
} PassHow;               // add them up

// Each puts one more layer on top.
void start_through(Starting *s, const Clip *c, Passage p, unsigned how);
void start_for_contact(Starting *s, const PlannedChange *p);
void start_at(Starting *s, const Clip *c, float leave, float enter);
void start_loose(Starting *s, const Clip *c);
bool start_again(Starting *s, const Clip *c);

bool door_opens(const Door *out, float phase, const Door *in);
float feet_within(const CyclePart *parts, int count, float x);  // how far through their steps the feet are
float feet_apart(const Door *out, float phase, const Door *in); // 1: they agree, or do not matter

// The first pair of doors that fit each other when the old clip is at `phase`.
bool find_doors(const Clip *old, const Clip *c, float phase, const Door **out, const Door **in);

// ---- how far a change has got ----

bool has_reached_door(const Timeline *t, int layer); // its first door, or the last of a clip that only leads there
bool is_in_first_door(const Timeline *t);            // of a clip from one of the three sets for standing ready

#endif
