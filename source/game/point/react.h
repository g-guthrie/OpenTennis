// How a player can take the end of a point (play/reacting.c). The lists of clips ask for the three intensities.
#ifndef GAME_REACT_H
#define GAME_REACT_H

#include "../names.h"
#include "../player/choose.h"

#include <stdbool.h>

typedef enum Intensity {
    INTENSITY_LOW = (int)NAME_LOW,
    INTENSITY_MEDIUM = (int)NAME_MEDIUM,
    INTENSITY_HIGH = NAME_HIGH
} Intensity;

enum { WOOD_UP = (int)NAME_WOOD }; // a sort of shot: up off the frame; the point can also have ended so

typedef struct Taste {
    float low, medium, high;
} Taste; // how often he shows it so

typedef struct Temper {
    Taste high, medium, low;
} Temper; // by his mood

typedef enum IdleOf {
    IDLE_AT_BASELINE = NAME_BASELINE,
    IDLE_AT_NET = NAME_VOLLEY,
    IDLE_BESIDE = NAME_ON_BODY,
    IDLE_FAR_BESIDE = NAME_FAR_POS
} IdleOf;

typedef struct Reaction {
    Intensity mood, shown, other, last;
    bool seems_won, wins_match;
    bool gesture[SWITCHES];
    IdleOf idle, volley_idle; // volley_idle: 0 when there is none
} Reaction;

#endif
