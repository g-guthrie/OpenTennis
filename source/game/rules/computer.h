// The computer's player: how he plays, and what he goes by.
//
// He has one of four styles (computer_styles.c). A style is a list of plays, each with how much he likes it. When he has to decide,
// every play says how well it suits the moment; that is added to the liking, and he draws one: twice the sum, twice as likely.
// The play then says how he does it: how likely each shot and each corner is. So
//   what a style likes            computer_styles.c      begin here: one line a play
//   when a shot suits, and how    computer_shots.c       rallies, attacks, lobs, returns ...
//   how he serves                 computer_serves.c
//   where he waits, when he runs, how well he times      computer_moves.c
#ifndef GAME_COMPUTER_RULES_H
#define GAME_COMPUTER_RULES_H

#include "rules.h"
#include "../math/spot.h"

typedef struct Play {
    float (*suits)(const Among *a); // about -1 to 1. NULL: always as much as it is liked
    ShotHabit (*shot)(const Among *a); // how he plays it; a serve has the next one instead
    ServeHabit (*serve)(const Among *a);
    bool not_at_a_smash;            // no answer to a ball that asks to be put away
} Play;

typedef struct Liking {
    const Play *play;
    float much;
} Liking; // the first of a list is what he does when nothing suits; the last has no play

enum { MOST_LIKINGS = 12 };

typedef struct Style {
    uint32_t name;
    Liking shots[MOST_LIKINGS], returns[MOST_LIKINGS], serves[MOST_LIKINGS];
    WaitHabit (*waits)(const Among *a);            // until the other one has hit: at the net or at the baseline
    float reacts_after;     // ticks
    float comes_in_from;    // he follows a good shot to the net from as near as this, cm. 0: never
    bool follows_drop_shots;
} Style;

const Style *find_style(uint32_t name); // the first, if there is none of that name

extern const Play RALLY, DEFENDER_RALLY, OPEN_COURT, ATTACK, DEFENDER_ATTACK, ATTACKER_ATTACK, TO_CORNERS, ATTACKER_TO_CORNERS, WRONG_FOOT,
    DEFENDER_SLICE, ALL_ROUNDER_SLICE, DEFEND, DEFENDER_DEFEND, PASS, HIGH_LOB, DROP, DEEP_RETURN, SHORT_RETURN;
extern const Play SERVE_BY_BUTTON, SERVE_BY_STICK, SERVE_AND_COME_IN, SPIN_SERVE_AND_COME_IN;
WaitHabit defender_waits(const Among *a);
WaitHabit attacker_waits(const Among *a);
WaitHabit serve_and_volley_waits(const Among *a);
WaitHabit all_rounder_waits(const Among *a);
RunHabit computer_runs(const Among *a); // how he sets off for a ball

// ---- how the rules ask ----

// From 0 to 1 between two limits, and from 1 to 0.
static inline float grows(float x, float from, float to) { return as_share((x - from) / (to - from)); }
static inline float fades(float x, float from, float to) { return 1.0f - grows(x, from, to); }

// Where a player stands, in cm. The court is the same on both sides of the net and of the middle.
static inline float off_net(const State *who) { return fabsf(who->place.x); }
static inline float off_middle(const State *who) { return fabsf(who->place.z); }

// How far it is to the ball: 0 (2 metres) to 1 (6 metres).
static inline float is_far(const State *me) { return grows(me->outlook.distance, 200, 600); }

#endif
