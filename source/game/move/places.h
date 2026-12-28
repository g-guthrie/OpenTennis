// Which stretches of the ball's way a player can play, on either side of the ball, and how well each place there suits.
// Everything in the player's own view; cm, ticks and metres a second.
#ifndef GAME_PLACES_H
#define GAME_PLACES_H

#include "../names.h"
#include "planner.h"

enum { AT_SMASH = NAME_SMASH, AT_NOTHING = (int)0xDDA489B8 }; // the others of StrokeAt; AT_NOTHING: out of reach

typedef struct Places {          // where to stand for every tick of the ball's way, with the ball on one side
    bool is_around, is_forehand; // is_around: the side to run round the ball for
    const Spot *at;
    const float *speed;
    const int *kind;
    int count;        // speed: needed to be there in time
    Spot first, last; // the ends of the list; when it is empty still those of the one before
} Places;

// Where the ball can be met: a place for every tick of its way, for both sides, as long as they lie in the area.
typedef struct Heights {
    float low[2], low_smash[2], high_smash[2];
} Heights; // [1]: of a volley. Up to low; from low_smash to high_smash

typedef struct PlaceRule {
    float beside[2], beside_smash[2]; // forehand and backhand: how far beside the ball a right-hander of this build stands
    Spot area;
    Heights heights;
    float volley_within;
    Line half_volley; // half_volley: ticks after the bounce that still count as a volley
} PlaceRule;

typedef struct BallComing {
    Spot at;
    int tick, bounces;
} BallComing; // in the world

typedef struct PlaceRoom {
    Spot *at;
    float *speed;
    int *kind;
} PlaceRoom;

// Forehand or backhand, and to which side: left-handers the other way round
float side_of(bool is_left_handed, const float of[2], bool on_first_side);

typedef struct WholeWay {
    const BallComing *at;
    int count, bounce;
} WholeWay; // bounce: the place at which it comes down

void lay_places(Places p[2], const PlaceRoom room[2], const PlaceRule *k, const WholeWay *ball, bool is_far, bool is_left_handed);

// The speed the player needs to every place, 0 to where they stand already; the least of all comes back.
typedef struct SpeedRule {
    float reach[2], there, there_hurried;     // reach: ahead and to the side, for a volley
    float ready, ready_hurried, ready_volley; // ticks they want to be there before the ball
    Table turning;
    Line waits; // waits: by the distance from the ball's line
} SpeedRule;

typedef struct SpeedNow {
    Spot place;
    bool is_far, hurries;
    int tick;
    const Lately *lately;
    const ComingWay *way;
    float held_back; // held_back: until the clip lets them go
    const BallComing *ball;
    int count, bounce;
    BallLine line;
} SpeedNow;

float needed_speeds(float *speed, const Places *p, bool is_first, const SpeedRule *k, const SpeedNow *n);
void find_way_around(Places p[2], Spot soon, float too_far); // past the ball first; only one side can be that

typedef struct Stretch {
    Spot first_at, last_at;
    float least;
    int first, last;
} Stretch; // ticks in a row; least: speed needed

typedef struct Stretches {
    bool is_known;
    float least, least_ground, least_volley;
    Stretch *of;
    int count, room;
} Stretches;

// How a player is ready to run: in steps, at a jog, in a rush, round the ball, to a smash with the forehand or backhand.
typedef struct RunRule {
    bool is_around, may_volley, is_smash, forehand_only, backhand_only;
    float most, most_volley;
} RunRule;

typedef struct RunNow {
    Spot place, bounce;
    bool has_bounce, is_human, comes_in; // comes_in: the way to the net is held
    bool passes_far;                     // the ball's line is more than 2 m beside
    bool in_steps;                       // the rule is the one for steps
    bool is_set, set_forehand;           // the stroke is decided on
} RunNow;

// One place after the other through all stretches of a side: for (int i = next_place(s, -1); i >= 0; i = next_place(s, i))
int next_place(const Stretches *s, int i);
int first_place(const Stretches *s);
int last_place(const Stretches *s);

void find_stretches(Stretches *s, const Places *p, const RunRule *k, const RunNow *n);

typedef struct SideRule {
    bool by_way, by_worth;
    Line worth;
} SideRule; // worth: how much slower the other side has to be

typedef struct SideNow {
    bool in_rush, near_net;
    Spot place, soon, bounce, end;
} SideNow; // soon: in 20 ticks; end: of the ball's way

void choose_side(Stretches s[2], const Places p[2], const SideRule *k, const SideNow *n); // after both are found

// What a person's stick says about each place, 0 to 1.
typedef struct StickRule {
    Line forward, back, there, counts;
} StickRule; // by heading, by heading, by distance from the way, by the angle it is seen under

typedef struct StickNow {
    Spot place;
    Push stick;
    float ball_heading;
} StickNow; // both headings in the player's own view

void read_stick(float *suits[2], Stretches s[2], const Places p[2], const StickRule *k, const StickNow *n);

// What a place is judged by. The judging itself is a table of the game's (graphs), one for each of volley and ground.
typedef struct Judged {
    Spot at;
    float height, suits, speed, highest, least;
    bool is_out;
} Judged; // is_out: worth -1, never asked

typedef struct JudgeNow {
    const Coming *way;
    int bounce;    // extra: a number for each place that goes to the tables, two apart
    float highest; // highest: the ball after its bounce
    Spot place;
    bool is_human, is_choosy; // is_choosy: people get what costs about the same for the same
    bool stays_volley, stays_ground, volleys, hurries;
    float far;
    Line as_good;
} JudgeNow;

void judge(Judged *out, const Stretches s[2], int side, const Places *p, const float *suits, const JudgeNow *n);
void judge_kind(Judged *out, const Stretches s[2], int side, const Places *p, const float *suits,
    const JudgeNow *n); // n->volleys, or strokes

// Another place, now that all are judged: the best one, unless the old one can still be reached and the best lies in another stretch.
typedef struct PlaceChoice {
    int place;
    bool on_first_side;
} PlaceChoice;

typedef enum PlacesOf { ANY_PLACE, ONLY_STROKES, ONLY_VOLLEYS } PlacesOf;

// Worth most; -1: none
PlaceChoice best_place(const Stretches s[2], const Places p[2], const float *const worth[2], PlacesOf what);
int last_volley(const Stretches s[2], const Places p[2]);       // -1: none
bool ends_at_baseline(const Stretches s[2], const Places p[2]); // begins before, ends as a stroke from the baseline
Range all_stretches(const Stretches s[2]);                      // the first to the last of both sides; -1: none

bool choose_anew(PlaceChoice *c, PlaceChoice best, const Stretches s[2]); // false: it stays with the old one

float nearest_volley(const Places *p, Spot place); // squared

static inline bool is_far_from_volley(const Places p[2], Spot place)
{
    return at_most(nearest_volley(&p[1], place), nearest_volley(&p[0], place)) > 40000.0f;
}

// How well a run begins, told once for every run.
typedef enum RunLook { RUN_BAD = (int)NAME_BAD, RUN_MEDIUM = (int)NAME_MEDIUM, RUN_GOOD = (int)NAME_GOOD } RunLook;

static inline RunLook look_of_two(float x) { return x < 0.5f ? RUN_BAD : RUN_GOOD; }

static inline RunLook look_of_three(float x) { return x < 0.33f ? RUN_BAD : x < 0.66f ? RUN_MEDIUM : RUN_GOOD; }

float heading_to(Spot s, Spot from);
float apart_from(Spot s, Spot a, Spot b); // squared, to the nearest point between a and b

#endif
