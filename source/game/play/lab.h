// The new game: six strokes from the ground, each a weapon of its own, made of nothing but numbers that anybody can see and change while the
// match goes on. A button that is tapped plays finesse and needs no time; one that is held plays with as much power as he has earned by
// standing still. Where the balls come down and how far they scatter, how fast, how high over the net and with how much spin they fly, how
// they bounce, what each shot minds, and how hard it is to time a ball of the one sort with a shot of the other: lab_words.c has them all.
//
// Where a ball comes down is picked first. Then of speed, height over the net and spin two can be chosen, and the third follows.
// Serves, returns, volleys, lobs, drop shots and smashes are the original's, but for what LabOther says of them.
#ifndef GAME_LAB_H
#define GAME_LAB_H

#include "../flight/arc.h"
#include "../swing/press.h"
#include "contact.h"

enum { LAB_SHOTS = 6, LAB_TAPS = 3 }; // flat, topspin and slice with a tap; then the same three held

typedef enum LabNumber { // of each of the six; lab_words.c says what each is
    // speed and flight
    SPEED,
    MOST_SPEED,
    SPEED_GAINS,
    CLEARANCE,
    SHORT_CLEARANCE,
    SPREAD_CLEARANCE,
    FOLLOWS,
    BORROWS,
    // spin and bounce
    SPIN,
    SPIN_GAINS,
    SIDESPIN,
    SIDE_KICK,
    BOUNCE,
    SKID,
    SPIN_KEPT,
    // where it comes down
    DEEP_DEPTH,
    DEEP_SIDE,
    MIDDLE_DEPTH,
    MIDDLE_SIDE,
    SHORT_DEPTH,
    SHORT_SIDE,
    FREE_DEPTH,
    WIDE_SHORT,
    // how tightly it clusters
    SPREAD_DEPTH,
    SPREAD_SIDE,
    SHORT_SPREAD,
    SLOW_SPREAD,
    CROSS_SPREAD,
    LINE_SPREAD,
    CHANGE_SPREAD,
    // timing
    OWN_TICKS,
    // meter
    CHARGE_RATE,
    EMPTY,
    EMPTY_SHORT,
    EMPTY_SPREAD,
    EMPTY_SPIN,
    // contact
    LOSES_LOW,
    LOSES_HIGH,
    LOSES_STRETCHED,
    HARD_SPIN,
    LEAST_STRENGTH,
    // how it fails
    MISTIMED_SPREAD,
    MISTIMED_STRENGTH,
    MISTIMED_SPIN,
    MISTIMED_SHORT,
    MISTIMED_MIDDLE,
    MISTIMED_WIDE,
    MISTIMED_HIGH,
    EARLY_LONG,
    LATE_LOW,
    FRAMES,
    RUN_SHORT,
    RUN_MIDDLE,
    // feet and breath after it
    RECOVERS,
    TIRES,
    LAB_NUMBERS
} LabNumber;

typedef enum LabRule { // what counts for every shot
    // timing
    DYNAMIC,
    SITTER_TICKS,
    GIFTS,
    LEAST_PERFECT,
    MOST_PERFECT,
    IDEAL_TICKS,
    EARLY_SHARE,
    VERY_GOOD,
    GOOD_TICKS,
    POOR_TICKS,
    WORST_TICKS,
    PENALTY,
    CONTACT_TICKS,
    RUN_TICKS,
    SPEED_TICKS,
    SPIN_TICKS,
    LOW_SPIN_TICKS,
    RISE_TICKS,
    FALL_TICKS,
    HALF_TICKS,
    RUSH_TICKS,
    REACH_TICKS,
    BALANCE_TICKS,
    TIRED_TICKS,
    // meter
    FULL_TICKS,
    METER_AT_1,
    METER_AT_2,
    METER_AT_3,
    METER_AT_5,
    TAP_TICKS,
    RING_CLOSES,
    RED_BONUS,
    METER_CURVE,
    METER_WANES,
    PLANTED,
    OVER_LOSES,
    TIRED_METER,
    // contact
    COMFORT_LOW,
    COMFORT_HIGH,
    STATURE,
    FOREHAND_HIGH,
    TWO_HANDED_HIGH,
    ONE_HANDED_HIGH,
    HARD_SPREAD,
    HARD_SHORT,
    REACH_EASY,
    REACH_FAR,
    JAM_LOSES,
    HALF_LOSES,
    RISE_LOSES,
    FORWARD_GAINS,
    RUN_SPREAD,
    RUN_LOSES,
    STUMBLE_SPREAD,
    STUMBLE_LOSES,
    // court position
    ANGLE_FROM_DEEP,
    CLOSER_LOWER,
    SLOW_BALL,
    FAST_BALL,
    AWAY,
    BASE_MARGIN,
    SIDE_MARGIN,
    // movement
    RUN_SPEED,
    FORWARD,
    SIDEWAYS,
    BACKWARD,
    GETS_GOING,
    WRONG_FOOTED,
    RECOVERY,
    TO_NET,
    ASSIST_TICKS,
    // ratings
    EQUAL_PLAYERS,
    SKILL_SPREAD,
    SKILL_TIMING,
    SPIN_BY_RATING,
    SLOWEST,
    SPEED_BY_RATING,
    PRESSURE,
    // stamina
    RUN_TIRES,
    STROKES_TIRE,
    RESTS,
    TIRED_RATING,
    TIRED_SPEED,
    // luck
    PERFECT_LUCK,
    LONGEST_MISS,
    EVEN_LUCK,
    SPEED_LUCK,
    NET_LUCK,
    CORD,
    // court
    COURT_BOUNCE,
    COURT_SPEED,
    COURT_KICK,
    AIR,
    // returns
    RETURN_STROKES,
    CPU_CLEVER,
    CPU_TIMING,
    CPU_SAMENESS,
    CPU_DARES,
    CPU_NET,
    CPU_REACTS,
    LAB_RULES
} LabRule;

typedef enum LabMatch { // of an answer to a shot that comes
    MATCH_PERFECT,      // ticks in which it is hit perfectly
    MATCH_PRECISE,      // per cent: how precisely it is placed,
    MATCH_STRENGTH,     // and how strong it is
    MATCH_CALM,         // per cent of what a bad height takes that it does not mind
    MATCH_BORROWS,      // per cent more of their speed
    LAB_MATCHES
} LabMatch;

typedef enum LabOther { LAB_SERVE, LAB_SECOND_SERVE, LAB_RETURN, LAB_VOLLEY, LAB_LOB, LAB_DROP, LAB_SMASH, LAB_OTHERS } LabOther;

typedef enum LabOtherNumber { // measured by the original's
    OTHER_SPEED,
    OTHER_ERRORS,
    OTHER_FORGIVES,
    OTHER_DEEPER,
    OTHER_MISTIMED_DEEPER,
    OTHER_FROM_DEEP,
    OTHER_LOWER,
    OTHER_BENDS,
    OTHER_BOUNCE,
    OTHER_SKID,
    OTHER_ANSWERED,
    OTHER_MIDDLE,
    LAB_OTHER_NUMBERS
} LabOtherNumber;

typedef enum LabFollows { SPEED_FOLLOWS, CLEARANCE_FOLLOWS, SPIN_FOLLOWS } LabFollows;

typedef struct Lab {
    bool is_on;
    float shot[LAB_SHOTS][LAB_NUMBERS];
    float match[LAB_MATCHES][LAB_SHOTS][LAB_SHOTS]; // [the shot that comes][the answer]
    float rule[LAB_RULES];
    float other[LAB_OTHERS][LAB_OTHER_NUMBERS];
} Lab;

typedef struct LabWord {
    const char *name, *group, *label, *unit;
    float from, to, step;
    float usual[LAB_SHOTS]; // what is the same for all: only the first
} LabWord;

extern const char *const LAB_SHOT_NAME[LAB_SHOTS], *const LAB_OTHER_NAME[LAB_OTHERS];
extern const LabWord LAB_WORD[LAB_NUMBERS], LAB_RULE_WORD[LAB_RULES], LAB_MATCH_WORD[LAB_MATCHES],
    LAB_OTHER_WORD[LAB_OTHER_NUMBERS];

Lab lab_usual(void);
// Lines of `shot what value`: `held-flat speed 130`, `tap-slice meets-held-topspin 8`, `all full 55`, `serve speed 95`; # begins a comment.
// False: it does not know one of them.
bool lab_read(Lab *l, const char *text);
// All there is to set, a line each: shot|what|group|label|unit|from|to|step|usual. The length.
int lab_write(char *out, int most);
int lab_shot(Kind kind, bool is_held);

// ---- one shot, worked out ----

typedef struct LabStrike { // what he brings along
    float charge;          // 0 to 1; 1 for a tap
    float red;             // 0 to 1
    float height;          // of the contact, as a share of his own
    Hands hands;
    float stretch;                    // 0 to 1; and the next two:
    float runs;                       // as he hits: 1 at full speed
    float stumbles;                   // he goes backwards, or was wrong-footed
    float costs;                      // of bad timing, 0 to 1;
    float early;                      // -1: all of it for being late, 1: early
    float precise;                    // against the shot that came: 1 as usual, 2 half the spread
    float skill;                      // how good he is on this side now, 0 to 1: his rating, less what he is tired
    float incoming;                   // km/h
    float pace;                       // how fast this one turned out, of the speed the shot should have: 1 as it should
    float stature;                    // cm; 0: as most are
    float over;                       // held past a full meter, 0 to 1
    float forward, jams, half, rises; // into the ball; the ball at his body, just off the ground, on its way up: 0 to 1
    float stronger, calm,
        takes; // against the shot that came: 0.1: a tenth stronger; the share of a bad height, and of its speed on top
    bool is_rally;
    float came;              // the way the ball came, back again: how far aside for each cm along
    float to_middle, unsure; // a return: so much less to the side; and so much more spread, 0: as in a rally
} LabStrike;

typedef struct LabFlight {
    float speed, clearance, spin; // km/h, cm, newtons as in Struck
    float turns;                  // the same spin in turns a minute, above 0: topspin
    float borrowed, strength;     // km/h; 1: all there is
    float bends;                  // newtons, outward
    float net_height;             // cm, where it crosses
} LabFlight;

// How fast his shots turn out: an even bell. Its slow end is the same for everybody. The better he is on this side,
// the further up is its fast end, and the middle goes along. There is no rating for power: a shot is as fast as the stroke is good.
typedef struct LabPace {
    float slowest, fastest; // of the speed the shot should have. Four of five are between them
} LabPace;

LabPace lab_pace(const Lab *l, float skill);
float lab_pace_drawn(const LabPace *p, float luck); // luck: -1 the slowest, 0 the middle, 1 the fastest, and now and then beyond
float lab_skill(const Lab *l, float skill, float vigor);

float lab_strength(const Lab *l, int shot, const LabStrike *how);
LabFlight lab_flies(const Lab *l, int shot, const LabStrike *how, Arc *a,
    float net_height); // as he means it, from a->from to a->to; bad timing comes on top

typedef struct LabAim {
    float along, across; // -1 to 1. along: deep above 0; across: to the side where the target is to have z above 0
    bool is_free;        // nothing was pressed
} LabAim;

typedef struct LabCluster { // where the balls of a shot come down
    Spot middle;            // x: behind the net, z: from the middle of the court; cm
    float depth, side;      // four of five come down so near to it
} LabCluster;

LabCluster lab_cluster(
    const Lab *l, int shot, LabAim aim, Spot from, const LabStrike *how); // from: where he stands, the net at x 0

typedef struct LabTiming { // of a ball that comes, and of him who answers
    int comes, answer;     // comes: -1 for none of the six
    float power, sitter;   // how much power of the other one was earned; how easy a ball it is. 0 to 1, like the rest
    float suits, runs, skill;
    float lost;    // ticks, to all that made it hard
    float neutral; // frames for a perfect hit if what comes is none of the six; 0: as ever
} LabTiming;

Window lab_window(const Lab *l, const LabTiming *t);
float lab_match(const Lab *l, LabMatch what, const LabTiming *t,
    float else_it_is); // against the shot that comes; else: it is none of the six

// How a shot goes wrong. He swings as he meant to; bad timing takes from the speed and the spin that come off his racket, and turns the way
// it leaves it a little up or down. Where the ball comes down, or whether it passes the net at all, follows from how it flies then. So a
// shot with little room over the net and little spin is a dangerous one, and nobody has to say so.
typedef struct LabMiss {
    float speed, spin; // so much is left of each, 1: all
    float higher;      // cm over the net that the way it leaves the racket is off on the whole,
    float spread;      // and four of five so near to that
} LabMiss;

typedef struct LabLanding {
    Spot at;                      // where it comes down, or would without a net
    float above_net, speed, lift; // cm; km/h and newtons as it leaves the racket
} LabLanding;

LabMiss lab_misses(const Lab *l, int shot, const LabStrike *how);
LabLanding lab_goes(
    const Arc *a, const LabFlight *meant, const LabMiss *m, float luck); // a: as lab_flies() left it. luck: -1 to 1
float lab_suits(const Lab *l, int shot, const LabStrike *how);           // what the height and the stretch leave him, 0 to 1
float lab_meter_fills(const Lab *l, float pace);                         // in a tick; pace: how fast he moves, m/s
float lab_charge(const Lab *l, float loaded);                            // up to where the ring closes, 0 to 1,
float lab_red(const Lab *l, float loaded);                               // and beyond

#endif
