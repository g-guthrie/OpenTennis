// From the shot buttons to the shot a player asks for: which kind, how hard, when it was pressed and let go.
#ifndef GAME_PRESS_H
#define GAME_PRESS_H

#include "../player/body.h"
#include <stdbool.h>

typedef enum Kind { NO_KIND, FLAT, SLICE, TOPSPIN, LOB, SMASH, DROP_SHOT } Kind;

enum { SHOT_KEYS = 5 };

extern const Kind SHOT_KEY[SHOT_KEYS]; // the buttons there are, and what each asks for: flat, topspin, slice, lob, drop shot

typedef enum Stroke { STROKE_SLICE, STROKE_SMASH, FLAT_FINESSE, FLAT_POWER, VOLLEY_STANDARD, VOLLEY_POWER } Stroke; // which clips

// How long after the hit of the other side a button was pressed, or let go. ticks, less than 0: before it.
// Only people press; for the computer's players the time of the press is set to 0 by either.
bool pressed_after(float *after, const bool down[SHOT_KEYS], const int pressed[SHOT_KEYS], int hit_tick); // false: none is down
bool let_go_after(float *after, Kind let_go, const int released[SHOT_KEYS], int hit_tick);

typedef struct Button {
    Kind kind;
    bool is_down;
} Button;

typedef struct ShotRequest {
    Kind kind;
    bool flat, slice, topspin, lob, risk, powerful, medium, smash;
} ShotRequest;

ShotRequest ask(const Button *buttons, int count, bool goes_for_smash, bool risk);
void ask_drop(ShotRequest *a, bool chose_drop_shot); // its end: the rules made it a drop shot
void ask_how_hard(ShotRequest *a, bool powerful, bool medium, bool goes_for_smash);

// Risk and coming back after the shot count for the whole swing once their buttons were touched.
typedef struct KeptButtons {
    bool risk, comes_back;
} KeptButtons;

void keep_buttons(KeptButtons *k, ShotRequest *a, bool risk, bool comes_back, bool goes_for_smash);

Stroke stroke_for(Kind kind, bool is_tap, bool is_volley);
bool is_volley_now(bool has_place, bool was_volley, float volley);

// What the choice of a place on the ball's way looks at.
typedef struct PlaceFacts {
    float height, first, ticks_after_bounce, ticks_to_bounce, ticks_flown, speed;
} PlaceFacts;

PlaceFacts place_facts(Spot at, Spot speed, float first, int index, int first_index, int last_index, int tick, int hit_tick);

// ---- the pad, once a tick ----

typedef struct ShotButtons {
    bool down[SHOT_KEYS], pressed[SHOT_KEYS], let_go[SHOT_KEYS];
} ShotButtons; // pressed, let_go: in this tick

typedef struct ButtonsKept {
    Kind first;                                      // the shot button that was down first; kept until the swing is over
    bool is_asked, was_let_go;                       // is one kept; is that one up again
    int pressed_at[SHOT_KEYS], let_go_at[SHOT_KEYS]; // ticks of the match
} ButtonsKept;

void read_buttons(ButtonsKept *k, const ShotButtons *b, int now);

enum { STICK_KEPT = 64 }; // at most

typedef struct StickKept {
    float strength[STICK_KEPT], heading[STICK_KEPT];
    int count;
} StickKept; // where he pushed in the last ticks, by tick % count

void keep_stick(StickKept *k, float strength, float heading, int now);

#endif
