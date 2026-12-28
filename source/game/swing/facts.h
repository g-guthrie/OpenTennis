// What the rules that judge a shot are told.
#ifndef GAME_FACTS_H
#define GAME_FACTS_H

#include "aim.h"
#include "../move/dice.h"
#include <stdint.h>

// The swing itself carries two grades, one for power and one for control.
typedef enum Grade { GRADE_NONE, GRADE_VERY_GOOD, GRADE_GOOD, GRADE_NORMAL, GRADE_BAD, GRADE_VERY_BAD } Grade;

typedef struct Span {
    float from, to;
} Span;

typedef struct ShotGrades {
    Span power[5], aim[5], error[5];
    int formulas[2];
} ShotGrades; // by the grade, best first; formulas: in play, and when it returns a serve, from 1 on

typedef struct GradeFacts {
    Span power, aim, error;
    int formulas;
    float power_worth;
} GradeFacts;

void grade_facts(GradeFacts *f, const ShotGrades *g, Grade power, Grade control, bool is_receiving);

typedef struct StickSector {
    float way, cone;
} StickSector; // degrees

typedef struct StickRules {
    float rest;
    StickSector up, low, high, down;
} StickRules; // rest: under this it is held still

typedef struct StickSays {
    bool up, down, sideways, still, low, high;
} StickSays;

StickSays stick_says(Stick s, const StickRules *k);

// All in his own view
bool retreats_from_net(bool did, bool forced, float place_x, float contact_x, bool is_ground_stroke, bool is_ready);

#endif
