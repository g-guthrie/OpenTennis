// The serve: what a person asks for with a button (pressed for the toss, let go for the hit), what the computer decides instead, and what comes
// of it when the ball is struck. Ticks are sixtieths of a second; centimetres.
#ifndef GAME_SERVE_H
#define GAME_SERVE_H

#include "../names.h"
#include "../flight/ticks.h"
#include "../move/dice.h"
#include "../move/steer.h"
#include "../move/table.h"
#include "../math/spot.h"

typedef enum ServeStroke { SERVE_NONE, SERVE_FLAT, SERVE_SLICE, SERVE_TOPSPIN, SERVE_STROKES = 3 } ServeStroke;

typedef struct ServeAsk { // what is asked for, by the keys or by the computer
    bool tosses, hits;
    bool toss[SERVE_STROKES], hit[SERVE_STROKES]; // flat, slice, topspin: the button is down, and was let go
    bool stick_tosses; // the computer serves as if by the right stick now and then: its timing is perfect then
} ServeAsk;

// ---- a person

typedef struct HumanServe {
    ServeAsk ask;
    ServeStroke stroke; // that is under way; SERVE_NONE: no button was pressed yet
    int waited;         // ticks
} HumanServe;

void serve_with_keys(HumanServe *h, int first_wait, bool is_swinging); // each tick

// ---- the computer

typedef struct ServeHabit {     // of the computer. What a habit says nothing about is 0
    float slice, topspin, flat; // how likely, one against the other
    float left, centre, right;  // the same; as he sees it
    float halfway, deep;
    float misses;                // how likely it goes out, 0 to 1
    float holds, timing, aiming; // the button, 0 to 1; -1 early to 1 late; how well, 0 to 1
    float beyond;                // how far past the line when it goes out
    bool by_stick, comes_in;     // comes_in: to the net after it
} ServeHabit;

typedef struct ComputerServe {
    ServeAsk ask;
    bool comes_in;   // to the net
    float right, up; // where to
} ComputerServe;

void decide_serve(ComputerServe *c, const ServeHabit *w, Random *r);
void aim_serve(ComputerServe *c, const ServeHabit *w, bool is_far, Random *r);

// Where the computer stands to serve: now and then it takes another place along the line.
typedef struct ServePlaceRules {
    float chance, least_z, most_z;
} ServePlaceRules;

// True when it goes
bool place_for_serve(Steer *s, SteerBy *by, Spot place, bool is_second_court, const ServePlaceRules *p, Random *r);

// ---- the ball is struck

typedef struct Toss {
    int tick, let_go;
    bool is_let_go;
    int longest;
} Toss; // longest: ticks a full hold takes

bool let_go(Toss *t, int now); // the first time only; the original also marks the player's input

typedef enum ServeTiming {
    TIMING_EXCELLENT = 0x20E63862,
    TIMING_GOOD = (int)NAME_GOOD,
    TIMING_TOO_SOON = NAME_TOO_SOON,
    TIMING_TOO_LATE = NAME_TOO_LATE
} ServeTiming;

typedef struct ServeStrike {
    bool is_human, is_by_stick;
    float timing, hold, timing_shown;
    ServeTiming name; // told to the player; by stick it stays what it was
} ServeStrike;

// ticks_to_contact: still to come. curve: of the player's own serve; NULL: none is known. Not to be called when the stroke
// is planned already or this was done before. The caller then hands the serve to order_serve and to the planner of strokes.
void strike_serve(ServeStrike *s, Toss *t, int now, int ticks_to_contact, const Line *curve);

typedef enum ServeKind { KIND_FLAT = (int)NAME_FLAT, KIND_SLICE = (int)NAME_SLICE, KIND_TOPSPIN = (int)NAME_TOP_SPIN } ServeKind;

typedef struct ServeOrder {
    bool stroke[SERVE_STROKES], is_powerful, is_medium, by_button, by_stick;
    ServeKind kind;
} ServeOrder;

ServeOrder order_serve(const ServeAsk *a, float hold);

#endif
