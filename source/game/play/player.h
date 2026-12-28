// One player, whole. Everything he is, knows and does stands in one record, Competitor, and every function of play/ works on it.
#ifndef GAME_PLAYER_H
#define GAME_PLAYER_H

#include "../move/effort.h"
#include "../swing/press.h"
#include "../player/live.h"
#include "../point/react.h"
#include "../point/ready.h"
#include "../point/serve.h"
#include "../point/tiredness.h"
#include "../swing/moments.h"
#include "acts.h"
#include "court.h"
#include "striker.h"
#include "waiter.h"
#include "who.h"
#include "rule_files.h"
#include "shots.h"
#include "tuning.h"

enum { MOST_CURVES = 24 };

typedef struct ServeCurve {
    uint32_t name;
    Line timing;
} ServeCurve; // of a clip of a serve: how well it is timed, by ticks since the button was let go

// Everything the texts say about playing.
typedef struct Rules Rules;

struct Rules {
    Memory memory;
    MoveRules move;
    SwingRules swing;
    WaitRules wait;
    ShotRules shot;
    Actions actions;
    Box at_net, at_baseline;
    ServeCurve curve[MOST_CURVES];
    int curves;
    int serve_wait; // ticks before a person can serve
    ServePlaceRules serves_from;
    float far_out, most_x, most_z;
    float cuts_volley; // a person who pushes leaves so much of a volley's follow-through out, 0 to 1. Our own
    int last_moment, leaves_line_before, early_end;
    Temper temper[TEMPERS];
};

typedef struct PadNow {
    float right, up;
    bool shot[SHOT_KEYS], to_net, to_baseline;
} PadNow; // shot: as SHOT_KEY

typedef struct SideFacts { // what his side is told of the ball the other one has hit
    Kind shot;             // a drop shot counts as a slice
    int shot_at;           // its tick; NEVER: none in this point
    int hit_at;            // the same, also when the point was decided before
    float ball_lift;
    SideNumbers n;
} SideFacts;

typedef enum ComputerServes { TAKES_PLACE, ASKS_HABITS, DECIDES, AIMS, HAS_ASKED } ComputerServes; // what it does next

typedef struct Serving {
    int step; // 0 before the toss, 1 the ball is still in the hand, 2 it flies up
    bool shown, by_stick, was_struck;
    Toss toss;
    HumanServe person;
    ComputerServe computer;
    ComputerServes next;
} Serving;

struct Court;

struct Competitor {
    struct Court *court;
    const Rules *k;
    int who;
    const PlayerWho *is;
    const PlayerWho *plays_as; // whose ratings he has: his own, if they are not to be equal
    bool is_human, is_far, stick_is_far;
    Live *body;
    State s;
    BrainNumbers brain;
    float skill[64], mark[64];
    Talent talents[3];
    Among among; // him, the other one and what else the formulas look at
    int build;   // from the smallest to the tallest
    Mover move;
    Swinger swing;
    Waiter wait;
    Striker strikes;
    Serving serves;
    Acts acts;
    BallPath path;
    Worths likes, reaches;
    float like[LONGEST_WAY], reach[LONGEST_WAY];
    Lately lately;
    Habit habit;
    SideFacts side;
    Ray line;
    ShotNote note;    // of his last shot
    Tiredness rested; // what the next point begins with, once this one is settled (has_rested)
    bool has_rested;
    bool has_aimed, keeps_way;
    int steps_until;
    Spot ahead[MOST_WAY_AHEAD];
    ComingWay coming;
    PadNow now, before;
    bool is_assisted; // he sets off for the ball by himself
    int assisted_until;
    ShotButtons pressed;
    float fresh;        // how lively his body moves
    float rush;         // how fast it runs
    float footing;      // what is left of that as he turns round, wrong-footed; else 1
    float wrong_footed; // how badly, 0 to 1
    int turns_since;    // tick he got going the right way; NEVER: not yet
    Spot old_place;
    StickKept stick;
    Spot starts[2][2]; // where he serves from, and where he waits for a serve; by the court it goes to
    ServeTiming serve_timing;
    Reaction reaction;
    bool has_reacted;
    unsigned court_word; // which court he serves to, as the clips call it
    unsigned plays_of;   // which sort of clip he is in, as of the last tick
};

// ---- what his running and his swing ask of the rest of him ----

bool player_step_ended(Competitor *p);
bool player_plants(Competitor *p, const PlantWish *w, bool is_miss); // there is a last step to where he wants to stand
void player_gets_ready(Competitor *p);
void player_sees_ball(Competitor *p);
void player_sees_end(Competitor *p);

bool read_rules(Rules *k, const RuleFiles *f, char trouble[LONGEST_TROUBLE]);
void player_plays_as(Competitor *p, const PlayerWho *is, bool has_talents);
void open_player(Competitor *p, struct Court *c, const Rules *k, int who, const PlayerWho *is, LiveStage *stage);
void player_begins_point(Competitor *p);
void player_looks(Competitor *p);                        // everything he sees is looked up anew
void player_new_way(Competitor *p);                      // the ball goes another way now
void player_hears_pad(Competitor *p, const PadNow *now); // before anything else in a tick, also between two points
void player_reads_pad(Competitor *p);
void player_lays_pad_down(Competitor *p); // the computer plays him from now on
void player_steers(Competitor *p);
void player_strikes(Competitor *p);
void player_looks_ahead(Competitor *p);
void player_foresees(Competitor *p, Zone zone);   // where he will stand in half a second
void player_reacts(Competitor *p, bool is_early); // to how the point ended; is_early: he is just serving the fault
void player_moves_body(Competitor *p);            // once the tick is over

#endif
