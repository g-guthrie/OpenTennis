// Everything a player carries through a point, in one record: how he runs, what he does with the racket, the shot he plays, how tired he is.
#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "../point/tiredness.h"
#include "../swing/aim.h"
#include "../swing/computer.h"
#include "../point/serve.h"
#include "../move/between.h"
#include "receive.h"
#include "lab.h"

typedef struct Liveliness {
    float liveliness, vigor;
} Liveliness;

typedef struct ShotMade {
    float grade;                  // of the aim, 0 to 1, from careless to perfect
    float falls_short;            // cm
    float extra_side, extra_wide; // how far past the other one, cm
    float power, variation;
    float out_chance, net_chance;
    float beyond; // how far over the line, when it goes out
} ShotMade;

// ---- the parts of a player ----
//
// The record is one, so that everybody can look at all of it; but every group belongs to somebody, who alone changes it. The others ask
// him to, by calling a function of his. tools/match/owners.py sees to it.
//   legs     run.c run_enter.c run_states.c mover.c choosing.c gone.c      where he meets the ball, and how he gets there
//   racket   receive.c swinger.c search.c striker.c rally.c lab_play.c lab_mind.c aiming.c serving.c     the button, the swing, the shot
//   waiting  waiter.c      form  form.c      keys  keys.c
// player.c makes the record when he comes on court (open_player); a signal may be raised by anyone.

typedef enum BallBeside {
    BESIDE_NOT,
    BESIDE_RETURNER,
    BESIDE_AT_NET,
    BESIDE_ELSE
} BallBeside; // a ball that passes right beside him

typedef struct OnSide { // on which side of him he hits
    bool is_set, is_forehand;
    bool plays_left; // he is left-handed
    bool is_low;
    bool ball_is_low; // where the ball passes
    bool on_first;
    bool known[2];
    float least[2], needs[2];
    Range last[2]; // as they were judged
} OnSide;

struct State {
    bool is_human;        // By court.c
    Spot place;           // cm from the middle of the net, seen from his end. By player.c, senses.c
    Spot other_place;     // the same of the other one. By court.c
    Spot stood;           // when the other one hit last. By ball.c
    float other_trouble;  // how hard the other one gets to his shot. By ball.c
    int zone;             // at the baseline or in front, as a name. By court.c
    bool in_volley_zone;  // By court.c
    Meter passes;         // how far the ball will pass from him. By court.c
    float emergency;      // how badly he has to hurry, 0 to 1. By legs, waiting
    Steer steer;          // where he runs, where he faces, what is asked for. By legs, waiting, serving.c, acts.c
    SteerBy steered;      // what steers him. By legs, waiting, serving.c
    bool signal[SIGNALS]; // by Signal

    struct { // what he is good at, 0 to 1
        float serve, receiving, forehand, backhand, volley, power, speed;
    } rating; // By player.c, lab_play.c: in the new game nobody has a rating for power, it is that of the stroke

    struct { // what his hands do; the computer has none
        bool buttons[SHOT_KEYS];
        bool holds;          // one of them
        float across, along; // the stick, as he aims with it
        Push way;            // the same, as he runs with it
        bool to_net, to_baseline;
        bool turned_back, turned_to_net; // in this tick
    } pad;                               // By keys

    struct {         // how he runs to where he means to meet the ball
        RunTo now;   // what he does
        RunTo after; // what he goes on with after RUN_THERE, RUN_TURNS and RUN_BACKSTEPS
        int ticks;   // in what he does now
        int ticks_to_turn;
        RunRuleName rule; // by which the place was chosen
        int place;        // of the moments on the ball's way, the one he goes to. -1: none
        int last_place, place_at_plan;
        Spot chosen_from;
        int began;  // tick; -1: he has not
        int picked; // tick the plan began, for RUN_AS_WISHED; -1: none
        Push stick_at_plan;
        Push held_push; // the one that is held on to
        bool has_push, has_let_go, may_turn_first, turns, is_too_late, hurries, gave_up, is_near, step_ended;
        bool asks_step; // a new step is wanted
        bool may_arrive;
        bool runs_back; // from the net
        bool runs_back_far, means_ball, prefers_jog, was_told;
        int told_at; // tick; -1: never
        int counts;
        float own_pace, pace;
        float last_pace;  // that was set
        float least_pace; // that still gets him there
        bool has_pace, keeps_pace;
        float net_reach;     // how far from him he can meet a ball at the net, cm
        float volleys_to;    // how far from the net he volleys, cm
        Hold hold;           // the computer's player: how a hit of the other one stops him
        float ticks_running; // since he last stood
    } run;                   // By legs

    OnSide side; // By legs

    struct { // how he comes to the ball, and what stroke it is to be
        bool is_volley, is_smash;
        bool may_ground; // hit after the bounce
        bool goes_round; // to hit it with his better side
        BallBeside beside;
        uint32_t side;    // forehand or backhand, as a name
        float skill;      // his rating for this swing, 0 to 1
        bool is_crossing; // he has run round the ball
        bool is_planted;  // he stood in time, and set his feet
        bool shows;       // by a step where he will go
        bool presses;
        bool was_at_net;
        bool prefers_volley;         // the computer
        int looks_good, looks_begun; // as names
    } meets;                         // By legs

    struct { // until the other one hits
        float ticks_until_past, ticks_in_place;
        bool feet_in_middle, has_arrived;
        uint32_t before_hit; // what he does before the other one hits
    } wait;                  // By waiting

    struct { // what he would have to run for the shot that comes
        bool is_known;
        float ticks, distance, pace, speed;
        Spot at, ball, own, ball_own;
    } outlook; // By judging.c

    struct { // what he does with the racket
        SwingState state;
        int ticks;
        uint32_t kind, clip;
        uint32_t style;
        bool is_return;
        bool receives; // there is a ball to receive
        bool may_dive;
        bool backs_off;
        bool drops_run;    // what the clips and the feet were at
        bool was_set_free; // he is no longer bound to where he runs
        bool will_hit;
        bool has_missed;
        Spot contact_at;
        bool came_close, overreaches;
        int ticks_without; // on which nothing would have reached the ball
        float ticks_to_ball, ticks_abreast;
        int ball_left;
        float ball_speed;
        bool is_big; // a swing with more time to it
        bool is_good_volley;
        float off_frame_dice;
        uint32_t grade_power, grade_control;
    } swing; // By racket

    struct { // what is asked for: with the keys, or by the computer
        ShotRequest shot;
        KeptButtons kept;
        bool is_asked, is_let_go, holds_risk, may_let_go, may_again, again;
        float after, let_go_after;
        int times[3];
        float held; // 0 to 1 of the longest
        int held_ticks;
        bool is_medium, is_powerful;
        bool comes_in; // to the net, after the shot
        bool comes_in_now;
    } press; // By racket

    struct {             // the new game: play/lab.h
        bool is_on;      // this shot is one of its six
        bool is_held;    // past a tap: he plays with power
        float loaded;    // the meter, 0 to 1
        int ticks_full;  // it has been full for so long
        float pace;      // how fast he moved when the button came up, m/s
        Window window;   // ticks
        float ticks_off; // below 0: too early
        float costs;     // of bad timing, 0 to 1
        float suits;     // how much speed the height left him, 0 to 1
        float borrowed;  // of the other one's speed, km/h
    } rally;             // By racket

    struct {             // of the swing
        float at;        // -1: too early, 0: perfect, 1: too late
        float swings_at; // the same, for a swing that began now
        float skill;
        bool is_perfect;
        bool is_off, is_too_close;
    } timing; // By racket

    struct { // where the shot goes
        Aiming stick;
        bool is_free; // a ground stroke is planned and he aims already
        bool is_given;
        float strength;
        float quality, least, most, error_least, error_most, spread;
        Spot target;
    } aim; // By racket

    struct { // as the rules settle it
        uint32_t type;
        int rule; // which of SHOT_FORMULAS it goes by, from 1 on
        bool is_serve, serves_by_button, serves_by_stick;
        float toss_timing, toss_hold, power_least, power_most, power_worth, difficulty;
        float comfort; // how much he likes the place
        float ran;     // m
        float ran_at;  // m/s
        float dice;
    } shot; // By racket

    ShotMade made; // what the shot rules make of it. By racket

    struct { // the ball he hits, as it comes
        float speed, speed_at_contact, ticks_after_bounce, stick_burst, by_height;
        bool slice_poison, wrong_foots, is_first_volley, from_rush, is_drop, is_lob, is_return;
    } ball; // By racket

    float speed_weighed; // of the ball, at the last place that was weighed. By judging.c

    struct { // what the stick asks of the target
        bool deep, shallow, sideways, still, left, right;
    } room; // By racket

    Tiredness tired; // By form
    Liveliness legs; // how fast he moves. By form

    struct {      // how it goes
        int hits; // of this point
        float points_in_game, full_serves;
        bool leads;
        float slices; // in a row
        float topspins;
        bool on_a_run; // four points in a row
        bool is_game_point;
    } match; // By form

    struct { // how he takes the end of a point
        bool double_faulted, by_miss, was_careless, is_critical;
        float thrill, points_played;
    } end; // By reacting.c
};

// ---- what else the rules know ----

struct Style;

typedef struct BrainNumbers {  // of the computer
    const struct Style *style; // how he plays: rules/computer.h
    ShotHabit shot;            // what the habit said that he drew last
    ServeHabit serve;
    WaitHabit wait;
    RunHabit run;
    float chance_a, chance_b; // drawn anew for every habit, 0 to 1
    float second_draw;
    float speed_to_net, speed_to_baseline; // that he would need to be there in time, m/s
    float speed_round_ball;
    float far_from_best; // cm to his best place
    bool follows_shot;   // to the net
    bool he_runs_in;     // the other one, to the middle
    float reacts_after;
} BrainNumbers;

typedef struct MatchNumbers {
    float rally_hits;
} MatchNumbers;

typedef struct BallNumbers {
    float from_x, from_y, from_z;
} BallNumbers;

typedef struct SideNumbers {
    float topspin_comes;
} SideNumbers;

#endif
