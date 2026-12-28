// Which clip comes next. Somebody asks for something by name ("the third choice of this request"); lists say which clips
// will do; and a table of rules says which kinds of clips can go over into which, directly or by way of a third.
#ifndef GAME_CHOOSE_H
#define GAME_CHOOSE_H

#include <stddef.h>

#include "start.h"

enum { MOST_CANDIDATES = 2048, MOODS = 5, MOST_SPARE = 8 };

// ---- what the lists ask about the player ----

typedef enum Fact {
    FACT_VOLLEY_IDLE,
    FACT_IDLE,
    FACT_INTENSITY,
    FACT_OTHER_INTENSITY,
    FACT_LAST_INTENSITY,
    FACT_ATTITUDE,
    FACT_CATEGORY,
    FACT_REACTION_STYLE,
    FACT_CHANGE_QUALITY,
    FACT_OTHER_CHANGE_QUALITY,
    FACT_PLACE_ON_COURT,
    FACT_SPLIT_STEPS,
    FACT_SERVE_STYLE,
    FACT_RETURN_STYLE,
    FACT_BACKHAND,
    FACT_SURFACE,
    FACT_SERVE_AND_VOLLEY,
    FACT_SWING_SIDE,
    FACT_BEHAVIOUR,
    FACTS
} Fact;

// What a clip can be asked to go with. Left and right are turned round for a left-hander.
typedef enum Switch {
    SWITCH_SERVED_AT_ONCE,
    SWITCH_ACED_RIGHT,
    SWITCH_ACED_RIGHT_OTHER_COURT,
    SWITCH_ACED_LEFT,
    SWITCH_ACED_LEFT_OTHER_COURT,
    SWITCH_GIVES_UP_LEFT = 10,
    SWITCH_GIVES_UP_RIGHT,
    SWITCH_GOES_ON,
    SWITCH_TIRED,
    SWITCH_LOOKS_LEFT,
    SWITCH_DIVES,
    SWITCH_WOOD_UP,
    SWITCH_APOLOGIZES,
    SWITCH_APPLAUDS,
    SWITCHES,
    NO_SWITCH = -1,
    UNKNOWN_SWITCH = -2 // always off
} Switch;

typedef struct Facts {
    uint32_t is[FACTS]; // the sum of a name; 0: nothing is known
    bool on[SWITCHES];
} Facts;

// ---- what a clip has to be ----

typedef struct Tag {
    int word;
    uint32_t bit;
} Tag;

typedef enum ConditionKind { NEVER_TRUE, HAS_TAGS, HAS_FACT, HAS_FACT_IF_ANY, IS_NOT, ALL_OF, ANY_OF } ConditionKind;
typedef struct Condition Condition;

struct Condition {
    ConditionKind kind;
    Tag tag;
    Fact fact;
    bool is_exact; // all bits as they are, not only those asked for
    const Condition *of;
    int count;
};

// ---- the lists ----

typedef struct ClipGroup {
    uint32_t name;
    int first, count;
    const Condition *when;
} ClipGroup;

typedef struct ClipSet {
    uint32_t name;
    int first;
    const ClipGroup *groups;
    int count;
} ClipSet;

typedef struct Choice Choice;

struct Choice {
    const Choice *split; // not NULL: the first of two others if `split_by` is on, else the second
    Switch split_by;
    Switch only_with; // nothing unless this is on
    uint32_t set, group;
    const Condition *when;
};

typedef enum RequestKind { REQUEST_PLAIN, REQUEST_SWING, REQUEST_REACTION } RequestKind;

typedef struct Request {
    uint32_t name;
    RequestKind kind;
    bool can_follow; // also when something plays already
    const Choice *choices;
    int count;
} Request;

// How a kind of clip may go over into another.
typedef enum PairKind { PAIR_NEVER, PAIR_ALLOW, PAIR_LINK } PairKind;

typedef struct PairRule {
    PairKind kind;
    int leave, enter; // doors
    int set, group;   // PAIR_LINK: where the clip in between comes from
    bool has_freshness;
    Freshness freshness;
} PairRule;

// The names a fact can be, and the word of a clip's tags that has a bit for each.
typedef struct FactNames {
    int word;
    const uint32_t *names;
    int count;
} FactNames;

typedef struct Alike {
    const int *clips;
    int count;
} Alike;

typedef struct Library {
    const Clip *const *clips;
    int clip_count;
    const ClipSet *sets[2];
    int set_count[2]; // a man's, a woman's
    const PairRule *pair_rules;
    int pair_rule_count;
    const int *pairs;
    int kinds; // [from * kinds + to]: which of the rules; -1: none
    const Request *requests;
    int request_count;
    FactNames facts[FACTS];

    // reactions
    const Choice *first_reactions; // tried before the others
    int first_reaction_count;
    const Choice *reactions;
    int reaction_count;
    const Condition *const *reaction_order;
    int reaction_order_count;
    const Condition *can_react;
    Tag moods[MOODS]; // reactions with this tag do not go with the mood
    int rest_count;   // how many there are to rest
    int alike_word;
    const Alike *alike; // clips that rest together, by a bit of that word
    int alike_count;
} Library;

static inline const PairRule *pair_rule(const Library *l, int from, int to)
{
    const int rule = l->pairs[from * l->kinds + to];
    return rule < 0 ? NULL : &l->pair_rules[rule];
}

// ---- choosing ----

typedef struct Random {
    uint32_t a, b;
} Random;

uint32_t random_below(Random *r, uint32_t n);

typedef struct ClipList {
    int clip[MOST_CANDIDATES];
    int count;
} ClipList;

// Who asks, and how the clip is to be mixed.
typedef struct Asked {
    float lean, speed;
    int owner;
} Asked;

typedef struct Choosing {
    Starting s;
    const Library *lib;
    int setup; // 0: a man's movements, 1: a woman's
    Facts facts;
    Random *dice;
    bool moods[MOODS];         // how the player feels about the point
    int *rests;                // how long each reaction still rests
    PlannedChange step, swing; // step: the last one before a swing, or a swing at nothing

    ClipList fitting, usable, between;
    uint32_t fact_bits[FACTS]; // of each fact in its word, while clips are looked up

    // Left over from layers that were dropped: the next layer goes to the same act, on the same note.
    int spare_owner[MOST_SPARE], spare_reason[MOST_SPARE], spare_reasons;
    int last_reason;
} Choosing;

void clips_for(Choosing *c, const Choice *choice); // into `fitting`
bool request_has(const Library *lib, uint32_t request, uint32_t set, uint32_t group);
bool doors_go_together(const PairRule *r, int door, int enter); // by a rule that names no single door

void go_on(Choosing *c, uint32_t request, int choice, const Asked *by);   // after all that is to come
void go_over(Choosing *c, uint32_t request, int choice, const Asked *by); // as soon as it can be

// ---- the parts of a door ----

typedef struct PhaseSpan {
    float from, to;
} PhaseSpan;

static inline int door_parts(const Door *d) { return d->has_cycle ? d->cycle_count : 1; }

static inline PhaseSpan door_part(const Door *d, int i)
{
    return d->has_cycle ? (PhaseSpan){ d->cycle[i].from, d->cycle[i].to } : (PhaseSpan){ d->from, d->last };
}

#endif
