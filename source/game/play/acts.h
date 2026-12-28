// What a player is doing, tick after tick: the machine that every movement and every stroke goes through.
//
// An action ("jogs-to-ball", "last-steps-forehand", "swings") says which clips the feet may use, how fast they are played, what
// the player attends to meanwhile, and on which signals another action takes over. They all stand in actions.txt. Up to ten are
// remembered, as clips of the older ones are still fading out.
#ifndef GAME_ACTS_H
#define GAME_ACTS_H

#include "../move/feet.h"
#include "memory.h"
#include "rule_files.h"

struct Competitor;
struct Timeline;

// ---- the text ----

typedef enum MindPart { MIND_SERVES, MIND_AIMS, MIND_WAITS, MIND_RECEIVES, MIND_PARTS } MindPart;

typedef enum PaceBy { PACE_USUAL, PACE_OF_RUN, PACE_OF_LAST_STEPS, PACE_OF_PUSH } PaceBy;

enum { CORNERS = 4 };

typedef struct Area { // where he may be: he turns along the inner line and never gets past the outer one
    Spot inner[CORNERS], outer[CORNERS];
} Area;

typedef struct Lead {
    int signal;
    const struct Action *to;
} Lead;

typedef struct Action {
    const char *name;
    uint32_t request;                  // what its clips are asked for with
    const FeetWays *first_ways, *ways; // first_ways: for the tick it begins in; NULL: the same
    PaceBy pace_by;
    bool has_limit;
    float worn_out, fresh; // the most of its pace, when he is so
    bool eases;            // he may slide
    bool is_settled;       // its first clip is not asked for twice
    bool thinks[MIND_PARTS];
    bool only_sideways;    // before a serve: along the line and nothing else
    const Area (*area)[2]; // by the hand that holds the racket (left: 1), and by the court the serve goes to (left: 1)
    const Lead *lead;      // the first whose signal is given wins
    int leads;
} Action;

typedef struct Actions {
    const Action *serves, *returns; // the ones a point begins with
} Actions;

bool read_actions(Actions *a, Memory *memory, Text file, char trouble[LONGEST_TROUBLE]);

// ---- what he does ----

// What an act keeps of a clip it asked for. The note of one that led to another stays between the others after its layer has gone.
enum { MOST_KEPT = 20 };

typedef struct Kept {
    int reason;
    uint32_t set, group;
    bool is_link;
} Kept;

typedef struct Act {
    int id;
    const Action *action;
    bool is_on, is_new_way; // is_new_way: the feet have changed their way in this tick
    int zone;               // as they were when it asked for clips last
    Feet feet;
    Kept kept[MOST_KEPT];
    int clips; // how many it keeps, the oldest first
} Act;

enum { MOST_ACTS = 10 };

typedef struct Acts {
    Act act[MOST_ACTS];
    int first, count, last_id;
    bool asks_nothing;     // in this tick
    int users[MIND_PARTS]; // how many acts need this part of his mind: two while one takes over from the other
    bool has_run[MIND_PARTS];
    float ease; // 0 to 1, slides
} Acts;

void acts_begin(struct Competitor *p); // a point
void acts_end(struct Competitor *p);
void acts_tick(struct Competitor *p);
const Act *newest_act(const Acts *a); // NULL: he does nothing yet
const Area *area_of_act(const struct Competitor *p);
bool step_has_ended(const Act *a, const struct Timeline *t);

#endif
