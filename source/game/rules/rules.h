// The rules of play: small functions that say how good a shot is, how fast a player runs, what the computer likes to do.
#ifndef GAME_RULES_H
#define GAME_RULES_H

#include "../flight/forecast.h"
#include "../move/places.h"
#include "../play/state.h"
#include "../flight/fly.h"

#include <stddef.h>

// The talents a player can have. A rule asks for 1 if he has it, else 0.
typedef enum HasTalent {
    HAS_AMAZING1ST_VOLLEY,
    HAS_APPROACH_SHOTS_EXPERT,
    HAS_BETTER_ON_LONG_RALLIES,
    HAS_BRUTAL_VOLLEY,
    HAS_CRUSHING_PASSING_SHOT,
    HAS_DIESEL_HARD_HITTER,
    HAS_DIESEL_RETURNER,
    HAS_DIESEL_SERVER,
    HAS_DROP_SHOT_ARTIST,
    HAS_FATALITY,
    HAS_FOCUS_SERVICE,
    HAS_HIGHLY_FLAMMABLE,
    HAS_INSIDE_OUT_MASTER,
    HAS_INSTANT_ROCKET,
    HAS_LOW_VOLLEY_SPECIALIST,
    HAS_PASSING_SHOT_SNIPER,
    HAS_POWERFUL_SHOT_COUNTER,
    HAS_REACH_SWINGS_EXPERT,
    HAS_RETURN_SERVE_COUNTER,
    HAS_SEMI_VOLLEY_KING,
    HAS_SERVE_STICK_BERSERKER,
    HAS_SLICE_INVASION,
    HAS_SMELL_OF_BLOOD,
    HAS_SPIN_SERVE_MASTER,
    HAS_TENACIOUS_COCKROACH,
    HAS_TOPSPIN_INVASION,
    HAS_VOLLEY_SHOTS_ARTIST,
    HAS_WRONG_FOOT_EXPERT,
    TALENTS_KNOWN
} HasTalent;

// What the rules want to know about the clip he plays: 1 if it is so, else 0.
typedef enum ClipIs {
    CLIP_MOVES_TO_NET,
    CLIP_MISSES_WHEN_TIRED, // these two have no known name in the original
    CLIP_MISSES_WHEN_MISTIMED,
    CLIP_PUTS_AWAY,
    CLIP_REACHES,
    CLIP_IS_REFLEX,
    CLIP_FACTS
} ClipIs;

// Whom a rule is about, and who and what else there is. A rule looks at all of it and changes none of it: it answers.
typedef struct Among {
    const State *player, *opponent;
    const BrainNumbers *brain;
    const MatchNumbers *match;
    const BallNumbers *ball;
    const SideNumbers *side;
    const float *skill, *mark; // by HasTalent, by ClipIs
} Among;

typedef float (*Rule)(const Among *a);

uint32_t talent_name(HasTalent t);

typedef struct ClipTag {
    uint32_t group, name;
} ClipTag;

ClipTag clip_tag(ClipIs c);

// A curve through points x,y, x,y ... : straight from one to the next, level before the first and after the last. Two with the same x are a jump.
#define curve(x, ...)                                                                                                            \
    curve_through((x), (const float[]){ __VA_ARGS__ }, (int)(sizeof(float[]){ __VA_ARGS__ } / sizeof(float) / 2))
float curve_through(float x, const float *point, int count);

// A curve in a table.
typedef struct Curve {
    const float *point; // x,y, x,y ... as curve() takes them
    int count;          // 0: nothing
} Curve;
#define CURVE(...) { (const float[]){ __VA_ARGS__ }, (int)(sizeof(float[]){ __VA_ARGS__ } / sizeof(float) / 2) }
float along(const Curve *c, float x);

float mix(float a, float b, float share); // share 0: a, 1: b

// How good something is for a ball that is hard (ease 0), usual (0.8) or easy to play (1), and in between.
float by_ease_in_two(float ease, float hard, float nearly_usual, float usual, float easy);
float hits_in_rally(const Among *a);
float reaching(
    const Among *a, float usual, float expert); // what it costs to stretch for the ball; expert: with the talent for it

// ---- shots ----

enum { MOST_PREPARED = 6 };

typedef struct GroundStroke GroundStroke; // shots/shots.h

typedef void (*ShotRule)(const Among *a, ShotMade *made); // fills in a part of it

typedef struct ShotFormulas {
    const char *name;
    const GroundStroke *stroke; // NULL: it is none from the ground, or goes by a reckoning of its own
    ShotRule aim, prepares[MOST_PREPARED];
} ShotFormulas;

extern const ShotFormulas SHOT_FORMULAS[]; // up to one without a name

// ---- anybody ----

typedef struct StopsFor {
    float starts_within, lasts;
} StopsFor; // ticks: how a hit of the other one stops the computer's player

typedef struct WaitPlaces {
    Spot at_net, at_baseline;
} WaitPlaces; // in his own view

typedef float (*LikesPlace)(const PlaceFacts *at);
typedef float (*JudgesPlace)(const Judged *place);

extern const LikesPlace LIKES_PLACE[PHASES]; // how well he likes to hit from a place
float rule_score_place(float distance, float speed);
float rule_judge_place(const Judged *place);
float rule_judge_volley(const Judged *place);
float rule_judge_place_jogging(const Judged *place);
float rule_computer_judges_ground(const Judged *place);
float rule_computer_judges_volley(const Judged *place);
float rule_difficulty(float ran, float ran_at, float comfort);
float rule_trouble(float ease);
float rule_let_chance(float above_net);
Cord rule_net_cord(float luck);
Liveliness rule_liveliness(const Among *a, float vigor);
StopsFor rule_hold(const Among *a);
WaitPlaces rule_where_to_wait(const Among *a);
bool rule_is_volley_zone(const Among *a);
float rule_racket_reach(const Among *a);
float rule_tired_run(const Among *a, float far, float dice);
float rule_ease_of_run(const Among *a);
float rule_emergency_at_first(const Among *a);
float rule_own_pace(const Among *a);
float rule_net_reach(const Among *a);
bool rule_is_perfect(const Among *a);
bool rule_is_good_volley(const Among *a);
bool rule_has_time_to_volley(const Among *a);
bool rule_must_volley_now(const Among *a);
bool rule_must_swing_now(const Among *a);
bool rule_must_return_now(const Among *a);
bool rule_has_time_to_swing(const Among *a);
bool rule_hits_frame(const Among *a);
bool rule_react_joy(const Among *a);
bool rule_react_content(const Among *a);
bool rule_react_rage(const Among *a);
bool rule_react_annoyed(const Among *a);
float rule_computer_strike_quality(const Among *a);
float rule_strike_quality(const Among *a);
float rule_emergency(const Among *a);
float rule_legs_speed(const Among *a);
float rule_computer_lets_go(const Among *a);

#endif
