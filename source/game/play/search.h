// The kinds of swing. (search.c finds the one that may start now)
#ifndef GAME_SEARCH_H
#define GAME_SEARCH_H

#include "../names.h"
#include "../swing/press.h"

typedef enum SwingKind { // as the clips and the rules call them
    NO_SWING_KIND = 0,
    SWING_SLICE = NAME_SLICE,
    SWING_POWER = NAME_FLAT_POWER,
    SWING_FINESSE = NAME_FLAT_FINESSE,
    SWING_VOLLEY = NAME_VOLLEY_STANDARD,
    SWING_VOLLEY_POWER = NAME_VOLLEY_POWER,
    SWING_SMASH = NAME_SMASH,
    SWING_FATALITY = NAME_FATALITY,
    SWING_VOLLEY_REFLEX = NAME_VOLLEY_REFLEX,
    SWING_FLAT_RETURN = NAME_FLAT_RETURN,
    SWING_SLICE_RETURN = NAME_SLICE_RETURN,
    SWING_FLAT_TOO_LATE = NAME_FLAT_TOO_LATE,
    SWING_FLAT_GOOD_REACH = NAME_FLAT_GOOD_REACH,
    SWING_FLAT_BAD_REACH = NAME_FLAT_BAD_REACH
} SwingKind;

typedef struct SwingRow {
    unsigned kind, or_kind;
    int skill;
    bool only_unasked;
    unsigned talent;
} SwingRow; // or_kind: if there is none of the first, 0: nothing else; skill: a condition (When), 0: none; talent: what a player has to have for it

#endif
