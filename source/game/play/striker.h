// The moment the racket meets the ball: how well it is struck, where to, and what becomes of it.
#ifndef GAME_STRIKER_H
#define GAME_STRIKER_H

#include "swinger.h"
#include "../point/ending.h"
#include "../point/inout.h"
#include "../flight/forecast.h"
#include "../swing/verdict.h"
#include "../swing/target.h"

enum { MOST_TARGETS = 32 };

// The rules of the strike. (tuning.txt, shots.txt, targets.txt)
typedef struct ShotRules {
    ShotKind kind[SHOTS];  // how the ball of each shot flies
    int goes_to[SHOTS][2]; // its targets, by AimRows; -1: none of its own
    uint32_t target_name[MOST_TARGETS];
    TargetTable target[MOST_TARGETS];
    int targets;
    Line by_height[2][BUILDS]; // of a man, of a woman
    StickRules sectors;
    Line cord;
    float net_height, past_net;
    OutRoom room;
    float server_fast, server_cone; // when the server counts as coming to the net
} ShotRules;

// The shot as it was planned. The two players share one: what a strike does not work out stays from the last.
typedef struct PlannedShot {
    Spot from; // where the racket meets the ball
    float power, variation;
    Spot over_net;   // the cord where the ball passes it
    float above_net; // cm, as the formulas for a let see them
    bool only_just;  // it would touch the cord
    ShotAsk ask;
    Flight ball; // as it will fly; to be launched from here
} PlannedShot;

typedef struct Striker {
    Lines lines;          // where it has to land
    float from, to;       // degrees between which the ball can leave the racket of this swing
    const ShotKind *kind; // of this shot
    float speed;          // of the ball if nothing went wrong, km/h
    BallMode fate;
    Verdict verdict;
    bool has_volleyed;
    float racket_low; // how low he reaches, cm
} Striker;

void strike(Competitor *p);
void is_struck(Competitor *p, Spot to); // from where, how hard, and where to

enum { FROM_THE_NET = 50 }; // cm: no target is nearer to it

// ---- the new game: rally.c, from the button to the ball ----

void rally_sees_button(Competitor *p);        // whether this shot is one of its six, and whether it is held
void rally_hears_computer(Competitor *p);     // the same, once the computer has decided
bool rally_is_stroke(const Competitor *p);    // from the ground, in a rally
void rally_loads(Competitor *p);              // the meter, for a tick with the button down
void rally_times(Competitor *p);              // when the button comes up
float rally_off_balance(const Competitor *p); // 0 to 1, after he was caught the wrong way
const BallMoment *rally_meets_at(const Competitor *p);
Contact rally_contact_ahead(const Competitor *p); // as he lets go: how he will meet the ball
Contact rally_contact_now(const Competitor *p);

// ---- lab_play.c: what the numbers make of it ----

Window lab_times(const Competitor *p, const Contact *c);
void lab_strikes(Competitor *p);               // the whole shot
void comes_off_frame(Competitor *p);           // striker.c's
LabTiming lab_what_comes(const Competitor *p); // to him, before one knows where he will meet it
Window lab_would_bring(const Competitor *p, const Contact *c, int shot, float loaded, LabStrike *how);
void lab_forgives(Competitor *p); // any other stroke: its timing,
void lab_adjusts(Competitor *p);  // and its flight
float lab_feet(const Competitor *p);
float lab_tires(const Competitor *p);
float lab_recovers(const Competitor *p); // so much of the follow-through of his last stroke is left out, 0 to 1

// ---- lab_mind.c: the computer ----

typedef struct LabIdea {
    int shot; // -1: none
    LabAim aim;
    float worth; // how likely the point is won with it, 0 to 1
    bool comes_in;
} LabIdea;

// The best shot for whoever is to hit, if his meter will be that full by then. off: how many ticks he usually is off the ideal moment
LabIdea lab_best_idea(Competitor *p, float loaded, float off);
// All it would go by to judge such a shot, for the factory to learn from (tools/match/factory/learn.py). by: room for 40; how many there are.
int lab_judges_by(const Competitor *p, const LabIdea *i, float loaded, float off, float *by);
void lab_decides(Competitor *p);                    // the computer makes up its mind
float lab_reacts(const Competitor *p, float ticks); // and waits no longer than this
float lab_computer_off(Competitor *p);              // ticks it lets go too late, below 0 too early

// aiming.c
void sees_strike(Competitor *p); // first
void judges_strike(Competitor *p, Spot from);
Spot picks_target(Competitor *p);
Targets targets_with(Competitor *p, float quality);
void watches_server(Competitor *p);
void settles_power(Competitor *p);
Spot within_reach(Competitor *p);
void aims_past_opponent(Competitor *p, Spot me);
Verdict decides_in_or_out(Competitor *p, bool own_side);

// launching.c
void flies_over(Competitor *p);
void finds_net(Competitor *p);
void off_frame(Competitor *p);
void at_height(Competitor *p, float height);
void clips_cord(Competitor *p);
void goes_in(Competitor *p);
void goes_out(Competitor *p);
void stays_on_own_side(Competitor *p, Spot aimed);

void ball_has_left(Competitor *p); // it flies: this swing is done

#endif
