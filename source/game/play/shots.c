#include "shots.h"
#include "player.h"

#include <stdio.h>
#include <string.h>

// ---- targets.txt ----

static const char *const RING[] = { "safe", "bold", "lines", "out", "rest" };

enum { RINGS = 4, REST = RINGS, PLACES = 4, LONGEST_TARGET = 40 };

static const char *const TARGET_SAYS[] = { "at-net", "from-middle", "from-net", "from-net-wide", "from-back", "from-back-wide" };

enum { SAYS_AT_NET, SAYS_FROM_MIDDLE, SAYS_RINGS, RING_SETS = 4, TARGET_FACTS = SAYS_RINGS + RING_SETS };

static TargetRings *ring_set(TargetTable *t, int i)
{
    TargetRings *const set[RING_SETS] = { &t->net, &t->net_wide, &t->back, &t->back_wide };
    return set[i];
}

static bool read_places(const Said *s, int count, Spot *to) // behind the net, and across
{
    float at[2 * PLACES];
    if (!read_reals(s, 2 * count, at)) return false;
    for (int i = 0; i < count; ++i) to[i] = (Spot){ at[2 * i], 0.0f, at[2 * i + 1] };
    return true;
}

static bool read_rings(TargetTable *t, int set, const Said *s, unsigned *said) // said: a bit for each ring
{
    const unsigned all = (1u << (REST + 1)) - 1;
    TargetRings *to = ring_set(t, set);
    if (s->count == 2 && !strcmp(s->word[0], "as")) {
        const int other = find_word(TARGET_SAYS + SAYS_RINGS, set, s->word[1]);
        if (other < 0 || said[set]) return false;
        *to = *ring_set(t, other);
        said[set] = all;
        return said[other] == all;
    }
    const int ring = s->count ? find_word(RING, REST + 1, s->word[0]) : -1;
    if (ring < 0 || said[set] & 1u << ring) return false;
    said[set] |= 1u << ring;
    const Said places = { s->word + 1, s->count - 1 };
    return ring == REST ? read_places(&places, 1, &to->middle) : read_places(&places, PLACES, to->ring[ring].at);
}

static bool target_is_whole(const unsigned *said, unsigned facts)
{
    for (int i = 0; i < RING_SETS; ++i)
        if (said[i] != (1u << (REST + 1)) - 1) return false;
    return facts == 3;
}

// The target that is being read, and what was said of it.
typedef struct TargetSaid {
    TargetTable *to; // NULL: none yet
    unsigned rings[RING_SETS], facts;
    char name[LONGEST_TARGET];
} TargetSaid;

static bool begin_target(Reading *r, ShotRules *all, const Said *s, TargetSaid *t)
{
    if (s->count != 1 || strlen(s->word[0]) >= LONGEST_TARGET) return wrong(r, "needs one name");
    if (all->targets == MOST_TARGETS) return wrong(r, "is one too many");
    *t = (TargetSaid){ .to = &all->target[all->targets] };
    strcpy(t->name, s->word[0]);
    for (int i = 0; i < all->targets; ++i)
        if (all->target_name[i] == name_sum(t->name)) return wrong(r, "is there twice");
    all->target_name[all->targets++] = name_sum(t->name);
    return true;
}

static bool read_target_line(Reading *r, const Said *s, TargetSaid *t)
{
    const int what = find_word(TARGET_SAYS, TARGET_FACTS, r->w.word[0]);
    if (!t->to || what < 0) return wrong(r, "is not known here");
    if (what >= SAYS_RINGS) return read_rings(t->to, what - SAYS_RINGS, s, t->rings) || wrong(r, "cannot be that");
    float two[2];
    if (t->facts & 1u << what || !read_reals(s, 2, two)) return wrong(r, "cannot be that");
    t->facts |= 1u << what;
    *(what == SAYS_AT_NET ? &t->to->net_at : &t->to->middle_at) = two[0];
    *(what == SAYS_AT_NET ? &t->to->back_at : &t->to->wide_at) = two[1];
    return true;
}

bool read_targets(Rules *k, Text file, char trouble[LONGEST_TROUBLE])
{
    Reading r = begin_reading("targets.txt", file, trouble);
    TargetSaid t = { 0 };
    for (;;) {
        const Next is = next_said(&r);
        if (is == NEXT_BAD) return false;
        const Said s = { r.w.word + 1, r.w.count - 1 };
        const bool begins = is != NEXT_END && !strcmp(r.w.word[0], "target");
        if ((is == NEXT_END || begins) && t.to && !target_is_whole(t.rings, t.facts)) return lacks(&r, t.name, "is not complete");
        if (is == NEXT_END) return t.to || lacks(&r, "it", "is empty");
        if (!(begins ? begin_target(&r, &k->shot, &s, &t) : read_target_line(&r, &s, &t))) return false;
    }
}

// ---- shots.txt ----

typedef enum ShotSays {
    SAYS_AIM,
    SAYS_AIM_RETURN,
    SAYS_FORMULAS,
    SAYS_POWER,
    SAYS_AIMING,
    SAYS_ERROR,
    SAYS_STRONG,
    SAYS_WEAK,
    SAYS_LIFT_FROM,
    SAYS_LIFT_TO,
    SAYS_PUSH_FROM,
    SAYS_PUSH_TO,
    SAYS_SIDE_FROM,
    SAYS_SIDE_TO,
    SAYS_DRAG,
    SAYS_SLOWS,
    SAYS_UNSPINS,
    SAYS_RISES,
    SAYS_TURNS,
    SHOT_FACTS
} ShotSays;

static const char *const SHOT_SAYS[SHOT_FACTS] = {
    "aim",
    "aim-return",
    "formulas",
    "power",
    "aiming",
    "error",
    "strong",
    "weak",
    "lift-from",
    "lift-to",
    "push-from",
    "push-to",
    "side-from",
    "side-to",
    "drag",
    "bounce-slows",
    "bounce-unspins",
    "bounce-rises",
    "bounce-turns",
};

enum { GRADES = 5 };

#define BIT(says) (1u << (says))
static const unsigned OF_GRADES = BIT(SAYS_POWER) | BIT(SAYS_AIMING) | BIT(SAYS_ERROR); // all of them or none
static const unsigned MAY_LACK = BIT(SAYS_AIM_RETURN);
static const unsigned MAY_COME_AGAIN = BIT(SAYS_STRONG) | BIT(SAYS_WEAK); // a line for each height

static bool read_spans(const Said *s, Span to[GRADES])
{
    float number[2 * GRADES];
    if (!read_reals(s, 2 * GRADES, number)) return false;
    for (int i = 0; i < GRADES; ++i) to[i] = (Span){ number[2 * i], number[2 * i + 1] };
    return true;
}

static bool read_shot_number(Memory *memory, Said s, Number *n) // one number, or a curve
{
    n->kind = s.count == 1 ? NUMBER_FIXED : NUMBER_LINE;
    return s.count == 1 ? read_reals(&s, 1, &n->fixed) : read_curve(memory, &s, &n->line);
}

static bool read_goal(
    Memory *memory, Said s, Number *n, Goal *is) // what the number is, and the number: a curve for each height, too
{
    static const char *const WORD[] = { "seconds", "launch-speed", "height" }; // by Goal, from GOAL_SECONDS on
    const int word = s.count ? find_word(WORD, sizeof WORD / sizeof *WORD, s.word[0]) : -1;
    if (word < 0) return false;
    const Goal goal = (Goal)(GOAL_SECONDS + word);
    const bool is_first = *is == GOAL_NONE;
    if (!is_first && (*is != goal || n->kind != NUMBER_TABLE)) return false;
    *is = goal;
    ++s.word;
    --s.count;
    if (!s.count || strcmp(s.word[0], "at")) return is_first && read_shot_number(memory, s, n);
    n->kind = NUMBER_TABLE;
    return read_surface(memory, &s, &n->table);
}

static bool read_aim(const ShotRules *k, const Said *s, int *to)
{
    if (s->count != 1) return false;
    for (int i = 0; i < k->targets; ++i)
        if (k->target_name[i] == name_sum(s->word[0])) {
            *to = i;
            return true;
        }
    return false;
}

static bool read_formulas(const Said *s, ShotInfo *to)
{
    if (s->count < 1 || s->count > 2) return false;
    for (int i = 0; i < 2; ++i) {
        const char *word = s->word[i < s->count ? i : 0];
        if (!strcmp(word, "none")) continue; // for a shot nobody plays
        int is = 0;
        while (SHOT_FORMULAS[is].name && strcmp(SHOT_FORMULAS[is].name, word)) ++is;
        if (!SHOT_FORMULAS[is].name) return false;
        to->grades.formulas[i] = is + 1;
    }
    return true;
}

static bool read_shot_fact(Rules *k, int shot, ShotSays what, const Said *s)
{
    Memory *memory = &k->memory;
    ShotInfo *info = &k->swing.shot[shot];
    ShotKind *kind = &k->shot.kind[shot];
    switch (what) {
    case SAYS_AIM:
    case SAYS_AIM_RETURN: return read_aim(&k->shot, s, &k->shot.goes_to[shot][what - SAYS_AIM]);
    case SAYS_FORMULAS: return read_formulas(s, info);
    case SAYS_POWER: return read_spans(s, info->grades.power);
    case SAYS_AIMING: return read_spans(s, info->grades.aim);
    case SAYS_ERROR: return read_spans(s, info->grades.error);
    case SAYS_STRONG: return read_goal(memory, *s, &kind->goal, &kind->goal_is);
    case SAYS_WEAK: return read_goal(memory, *s, &kind->other, &kind->other_is);
    case SAYS_LIFT_FROM:
    case SAYS_LIFT_TO:
    case SAYS_PUSH_FROM:
    case SAYS_PUSH_TO:
    case SAYS_SIDE_FROM:
    case SAYS_SIDE_TO: return read_shot_number(memory, *s, &kind->spin[(what - SAYS_LIFT_FROM) / 2][(what - SAYS_LIFT_FROM) % 2]);
    case SAYS_DRAG: return read_reals(s, 1, &kind->drag);
    case SAYS_SLOWS: return read_curve(memory, s, &kind->speed_lost);
    case SAYS_UNSPINS: return read_curve(memory, s, &kind->spin_lost);
    case SAYS_RISES: return read_curve(memory, s, &kind->rebound);
    case SAYS_TURNS: return read_curve(memory, s, &kind->kick);
    case SHOT_FACTS: break;
    }
    return false;
}

bool read_shots(Rules *k, Text file, char trouble[LONGEST_TROUBLE])
{
    Reading r = begin_reading("shots.txt", file, trouble);
    unsigned said[SHOTS] = { 0 };
    int shot = -1;
    for (int i = 0; i < SHOTS; ++i) {
        k->swing.shot[i].name = name_sum(SHOT_SPELLED[i]);
        for (int j = 0; j < 2; ++j) k->shot.goes_to[i][j] = -1;
    }
    for (Next is; (is = next_said(&r)) != NEXT_END;) {
        if (is == NEXT_BAD) return false;
        const Said s = { r.w.word + 1, r.w.count - 1 };
        if (!strcmp(r.w.word[0], "shot")) {
            shot = s.count == 1 ? find_word(SHOT_SPELLED, SHOTS, s.word[0]) : -1;
            if (shot < 0) return wrong(&r, "needs the name of one of the shots");
            if (said[shot]) return wrong(&r, "is there twice");
            continue;
        }
        const int what = find_word(SHOT_SAYS, SHOT_FACTS, r.w.word[0]);
        if (shot < 0 || what < 0) return wrong(&r, "is not known here");
        if (said[shot] & ~MAY_COME_AGAIN & BIT(what)) return wrong(&r, "is there twice");
        said[shot] |= BIT(what);
        if (!read_shot_fact(k, shot, (ShotSays)what, &s)) return wrong(&r, "cannot be that");
    }
    for (int i = 0; i < SHOTS; ++i) {
        const unsigned lacking = ~said[i] & (BIT(SHOT_FACTS) - 1) & ~MAY_LACK;
        if (!said[i]) return lacks(&r, SHOT_SPELLED[i], "is missing");
        if (lacking && lacking != OF_GRADES) return lacks(&r, SHOT_SPELLED[i], "is not complete");
    }
    return true;
}

// ---- swings.txt ----

static const char *const LIST[] = { "asked", "big", "in-time" }; // by SwingRows
static const char *const STROKE[STROKES] = { "slice", "smash", "flat-finesse", "flat-power", "volley",
    "volley-power" }; // by Stroke

static const struct {
    const char *word;
    When when;
} CONDITION[] = {
    { "puts-away", WHEN_PUTS_AWAY },
    { "to-net", WHEN_TO_NET },
    { "perfect", WHEN_PERFECT },
    { "perfect-in-time", WHEN_PERFECT_IN_TIME },
    { "far", WHEN_FAR },
    { "very-far", WHEN_VERY_FAR },
    { "far-in-time", WHEN_FAR_IN_TIME },
    { "very-far-not-in-time", WHEN_VERY_FAR_NOT_IN_TIME },
    { "too-late", WHEN_TOO_LATE },
    { "fast-ball", WHEN_FAST_BALL },
    { "inside-out", WHEN_INSIDE_OUT },
    { "drop-shot", WHEN_DROP_SHOT },
    { "forward-volley", WHEN_FORWARD_VOLLEY },
    { "good-volley", WHEN_GOOD_VOLLEY },
    { "bad-volley", WHEN_BAD_VOLLEY },
    { "spectacular", WHEN_SPECTACULAR },
    { "skilled", WHEN_SKILLED },
};

enum { CONDITIONS = sizeof CONDITION / sizeof *CONDITION, MOST_LISTED = 16, MOST_SORTS = 16 };

static bool read_condition(const char *word, int *to)
{
    for (int i = 0; i < CONDITIONS; ++i)
        if (!strcmp(CONDITION[i].word, word)) {
            *to = (int)CONDITION[i].when;
            return true;
        }
    return false;
}

static bool read_swing(const Said *s, SwingRow *to) // SWING or SWING when CONDITION at-once
{
    if (!s->count) return false;
    *to = (SwingRow){ .kind = name_sum(s->word[0]) };
    for (int i = 1; i < s->count; ++i) {
        const char *word = s->word[i];
        if (!strcmp(word, "at-once")) {
            to->only_unasked = true;
            continue;
        }
        if (++i == s->count) return false;
        if (!strcmp(word, "or"))
            to->or_kind = name_sum(s->word[i]);
        else if (strcmp(word, "when") || !read_condition(s->word[i], &to->skill))
            return false;
    }
    return true;
}

static bool add_swing(Memory *memory, SwingList *list, const Said *s)
{
    SwingRow *row = list->row ? (SwingRow *)list->row : keep(memory, MOST_LISTED, sizeof *row);
    if (!row || list->count == MOST_LISTED || !read_swing(s, &row[list->count])) return false;
    *list = (SwingList){ row, list->count + 1 };
    return true;
}

bool read_swings(Rules *k, Text file, char trouble[LONGEST_TROUBLE])
{
    Reading r = begin_reading("swings.txt", file, trouble);
    SwingRules *to = &k->swing;
    for (Next is; (is = next_said(&r)) != NEXT_END;) {
        if (is == NEXT_BAD) return false;
        if (!strcmp(r.w.word[0], "reach-order")) {
            uint32_t *sort = keep(&k->memory, MOST_SORTS, sizeof *sort);
            const int count = r.w.count - 1;
            if (!sort || to->clips || !count || count > MOST_SORTS) return wrong(&r, "cannot be that");
            for (int i = 0; i < count; ++i) sort[i] = name_sum(r.w.word[i + 1]);
            to->clips = sort;
            to->clip_count = count;
            continue;
        }
        const int list = find_word(LIST, 3, r.w.word[0]), stroke = r.w.count > 1 ? find_word(STROKE, STROKES, r.w.word[1]) : -1;
        if (list < 0 || stroke < 0) return wrong(&r, "is not known here");
        if (!add_swing(&k->memory, &to->swings[list][stroke], &(Said){ r.w.word + 2, r.w.count - 2 }))
            return wrong(&r, "cannot be that");
    }
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < STROKES; ++j)
            if (!to->swings[i][j].count) return lacks(&r, LIST[i], "has nothing for one of the strokes");
    return to->clips || lacks(&r, "reach-order", "is missing");
}
