// What the computer's player does once a habit is drawn (rules/computer.h): he draws again, a shot and a corner, by how likely the habit
// makes them.
#ifndef GAME_COMPUTER_H
#define GAME_COMPUTER_H

#include "../move/dice.h"
#include "press.h"

// ---- the shot ----

// How likely each of these is, one against the other. What a habit says nothing about is 0.
typedef struct ShotHabit {
    float slice, topspin, flat, lob, drop;
    float left, centre, right;  // where he aims, as he sees it
    float close, halfway, deep; // close: to the net
    float holds;                // the button, 0 to 1
    bool comes_in;              // to the net after it
} ShotHabit;

typedef struct ShotWish {
    Kind button;
    bool is_drop_shot, comes_in; // is_drop_shot: a slice that risks all
    float aim_x, aim_z, held;
} ShotWish;

typedef struct ShotTime {
    int since, longest;
} ShotTime; // ticks since he could have pressed; that a button can be held

ShotWish wish_shot(const ShotHabit *h, bool puts_away, bool is_far, ShotTime t, Random *dice);

// Does the other side come to the net: turned towards it from the back, and at a run?
bool is_running_in(Spot place, Spot facing, float speed);

// ---- the way to the ball ----

typedef struct RunHabit {
    bool volley;      // he wants to meet it in the air, else after the bounce
    bool shows;       // by a step where he will go
    float rest_ticks; // before he runs
} RunHabit;

// ---- its hands ----

bool presses_now(int contact, int now, int most); // for a player from so many ticks before the hit; contact: none below 0
#endif
