// How a shot turns out. For each shot there is
//   aim_     how near to the lines it can be aimed      power_   how hard it is
//   faults_  how likely it goes out                     net_     how likely it goes into the net
#ifndef GAME_RULES_SHOTS_H
#define GAME_RULES_SHOTS_H

#include "../rules.h"

// ---- the numbers a shot goes by ----

typedef struct Inviting {
    float outside, inside, most; // from the middle of the court: nothing beyond outside, the most within inside
    Curve height;
} Inviting;

typedef struct Run {
    float slow, fast; // what a long run costs, at a jog and at full speed
    float from, to;   // the speeds in between
} Run;

// How easy a ball is to play, from 0 to 1: what each thing adds, mostly less than nothing.
typedef struct Ease {
    Curve height;
    Inviting inviting;
    bool late_only; // inviting only once the ball has come well up from the bounce
    struct {
        float from, to, costs;
    } speed;
    float usual;
    float stretched[2];   // without and with the talent for it
    float half_volley[4]; // at the bounce and 15 ticks after; then the same with the talent for it
    Curve tired, low_slice, wide;
    Run run;
    float leads, full_charge, topspin, puts_away;
    bool by_height;
} Ease;

// What the timing is worth, for a hard, usual and easy ball.
typedef struct ByEase {
    Curve hard, nearly_usual, usual, easy; // nearly_usual: as usual, if left out
} ByEase;

typedef struct BySkill {
    Curve hard, easy, hard_skilled, easy_skilled;
} BySkill;

// How much time there was: ticks since the ball came level; with little time to the ball the first counts, with much the second.
typedef struct TimeLeft {
    Curve hurried, unhurried;
    float from, to;
} TimeLeft;

typedef struct Scatter {
    float most, half, well_struck;
} Scatter; // how far from the aim, by the spread: at its worst, at half, and for a well struck ball

typedef struct Talents {
    bool inside_out_by_topspin; // which talent counts when he runs round the ball
    float inside_out, wrong_foot, slices, topspins, leads, approach, game_point, on_a_run, late_in_the_match;
} Talents;

typedef struct StrokeAim {
    Ease ease;
    ByEase timing;
    float planted[2]; // without and with skill
    bool is_finesse;
    bool dips; // at the feet of a player at the net
    Talents talents;
    float puts_away;
    float steps[2][4]; // the quality for each better grade, without and with skill
    Curve well_struck;
    Scatter scatter[2]; // usual, and for a deep shot
} StrokeAim;

typedef struct StrokeFaults {
    Ease ease;
    BySkill timing;
    bool by_charge; // a full charge costs what skill would save
    const Curve *long_rally, *beyond;
    float out_from; // a smaller error is still in
} StrokeFaults;

typedef struct Strength {
    float by_power, by_skill;
    Curve gives;
} Strength; // what his rating and his skill count for, and what comes of both

// Taking the pace of a fast ball.
typedef struct Counter {
    Curve timing, timing_skilled, pace_lost, pace_kept;
} Counter;

// A stroke with all he has. Pairs: for a hard ball and for an easy one.
typedef struct FullHit {
    Curve hard, easy; // the timing
    float charged[2], timed[2], planted, slices, topspins;
    bool passes;
} FullHit;

typedef struct StrokePower {
    Ease ease;
    ByEase timing;
    const Counter *counter;
    float approach, on_a_run;
    Curve on_a_run_adds;
    Strength strength;
    bool is_tamed; // the hardest hitters do not get all of it
    float puts_away_from; // a put-away has at least this power
    float most_without_strength;
    const FullHit *full;  // instead of timing and counter
} StrokePower;

struct GroundStroke {
    StrokeAim aim;
    StrokeFaults faults;
    StrokePower power;
};

// ---- parts.c ----

extern const Curve STEADIER, STEADIER_TILL_15, MUCH_STEADIER; // what is left of the errors as a rally grows longer
extern const Curve BEYOND_A_LITTLE, BEYOND_SOON;               // how far out, by the error
extern const Counter COUNTER_SLICE;
extern const ByEase RISK_POWER_TIMING;
extern const float USUAL_STEPS[4];

float ease_of_ball(const Among *a, const Ease *e); // what every shot counts; not yet kept between 0 and 1
float late_and_low(const Among *a, const Curve *height);
float on_the_run(const Among *a, const Run *r);
float ease_to_play(const Among *a, const Ease *e);
float ease_to_keep_in(const Among *a, const Ease *e);
float well_timed(const Among *a, float ease, const ByEase *t);
float steadier(const Among *a, const Curve *long_rally);
float mistimed(const Among *a, float ease, const BySkill *t, float skill); // 0: not at all
float error_between(const Among *a, float mistake);
float charge_costs(const Among *a);
float in_steps(float quality, const float *to); // 0.2, 0.4 ... 1
float scatters(const Among *a, const Scatter *s, float well_struck);
float time_left(const Among *a, const TimeLeft *t);
float approaches(const Among *a, float worth);
float power_between(const Among *a, float strength, float quality);
float risk_power(const Among *a, float quality);
float counters(const Among *a, const Counter *c, float skill);
float charged_up(const Among *a, float worth);
float passing_shot_finesse(const Among *a);
float passing_shot(const Among *a);
float inside_out_power(const Among *a);
float passing_shot_power(const Among *a);
float inside_out_risk(const Among *a);
float open_court(const Among *a, float worth);

// ---- usual.c ----

void variation_usual(const Among *a, ShotMade *made);
void aim_more_usual(const Among *a, ShotMade *made);
void passes_usual(const Among *a, ShotMade *made);
void passes_with_finesse(const Among *a, ShotMade *made);
void net_when_low(const Among *a, ShotMade *made);

// ---- stroke_numbers.c ----

extern const GroundStroke SLICE_WITH_FINESSE, TOPSPIN_WITH_FINESSE, FLAT_WITH_FINESSE, SLICE_USUAL, TOPSPIN_USUAL, FLAT_USUAL,
    SLICE_WITH_POWER, TOPSPIN_WITH_POWER, FLAT_WITH_POWER;

// ---- strokes.c ----

void aim_stroke(const Among *a, ShotMade *made); // these three go by the stroke of the shot's row in table.c
void faults_stroke(const Among *a, ShotMade *made);
void power_stroke(const Among *a, ShotMade *made);
void net_with_spin(const Among *a, ShotMade *made);
void net_flat(const Among *a, ShotMade *made);
void variation_topspin(const Among *a, ShotMade *made);

// ---- risks.c ----

void aim_topspin_risk(const Among *a, ShotMade *made);
void faults_topspin_risk(const Among *a, ShotMade *made);
void power_topspin_risk(const Among *a, ShotMade *made);
void aim_slice_risk(const Among *a, ShotMade *made);
void faults_slice_risk(const Among *a, ShotMade *made);
void power_slice_risk(const Among *a, ShotMade *made);
void aim_risk(const Among *a, ShotMade *made);
void net_risk(const Among *a, ShotMade *made);
void faults_risk(const Among *a, ShotMade *made);
void power_risk(const Among *a, ShotMade *made);
void aim_flat_risk(const Among *a, ShotMade *made);
void faults_flat_risk(const Among *a, ShotMade *made);
void power_flat_risk(const Among *a, ShotMade *made);

// ---- touch.c ----

void aim_drop_shot(const Among *a, ShotMade *made);
void net_drop_shot(const Among *a, ShotMade *made);
void faults_drop_shot(const Among *a, ShotMade *made);
void power_drop_shot(const Among *a, ShotMade *made);
void aim_lob(const Among *a, ShotMade *made);
void net_lob(const Among *a, ShotMade *made);
void faults_lob(const Among *a, ShotMade *made);
void power_lob(const Among *a, ShotMade *made);

// ---- volleys.c ----

void aim_volley_power(const Among *a, ShotMade *made);
void net_volley_power(const Among *a, ShotMade *made);
void faults_volley_power(const Among *a, ShotMade *made);
void power_volley_power(const Among *a, ShotMade *made);
void aim_volley_standard(const Among *a, ShotMade *made);
void net_volley_standard(const Among *a, ShotMade *made);
void faults_volley_standard(const Among *a, ShotMade *made);
void power_volley_standard(const Among *a, ShotMade *made);
void aim_volley_slice(const Among *a, ShotMade *made);
void faults_volley_slice(const Among *a, ShotMade *made);
void power_volley_slice(const Among *a, ShotMade *made);
void aim_volley_drop(const Among *a, ShotMade *made);
void net_volley_soft(const Among *a, ShotMade *made);
void faults_volley_drop(const Among *a, ShotMade *made);
void power_volley_drop(const Among *a, ShotMade *made);
void aim_smash(const Among *a, ShotMade *made);
void net_smash(const Among *a, ShotMade *made);
void faults_smash(const Among *a, ShotMade *made);

// ---- returns.c ----

void aim_return_flat(const Among *a, ShotMade *made);
void aim_return_topspin(const Among *a, ShotMade *made);
void aim_return_slice(const Among *a, ShotMade *made);
void faults_return_flat(const Among *a, ShotMade *made);
void faults_return_topspin(const Among *a, ShotMade *made);
void faults_return_slice(const Among *a, ShotMade *made);
void power_return_flat(const Among *a, ShotMade *made);
void power_return_topspin(const Among *a, ShotMade *made);
void power_return_slice(const Among *a, ShotMade *made);
void net_return_flat(const Among *a, ShotMade *made);
void net_return_spin(const Among *a, ShotMade *made);

// ---- serves.c ----

void aim_serve_flat_finesse(const Among *a, ShotMade *made);
void aim_serve_spin_finesse(const Among *a, ShotMade *made);
void aim_serve_flat_medium(const Among *a, ShotMade *made);
void aim_serve_spin_medium(const Among *a, ShotMade *made);
void aim_serve_flat_powerful(const Among *a, ShotMade *made);
void aim_serve_spin_powerful(const Among *a, ShotMade *made);
void aim_advanced_serve(const Among *a, ShotMade *made);
void net_serve(const Among *a, ShotMade *made);
void faults_serve_finesse(const Among *a, ShotMade *made);
void faults_serve_medium(const Among *a, ShotMade *made);
void power_serve(const Among *a, ShotMade *made);
void net_serve_powerful(const Among *a, ShotMade *made);
void net_advanced_serve(const Among *a, ShotMade *made);
void faults_serve_powerful(const Among *a, ShotMade *made);
void faults_advanced_serve(const Among *a, ShotMade *made);
void power_serve_powerful(const Among *a, ShotMade *made);
void power_advanced_serve(const Among *a, ShotMade *made);

#endif
