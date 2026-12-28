// Reads actions.txt: what a player can be doing, and what comes after it.
#include "acts.h"
#include "text.h"
#include "run.h"
#include "../player/bones.h"

#include <stdlib.h>
#include <string.h>

enum { MOST_ACTIONS = 96, MOST_FEET = 48, MOST_AREAS = 16, MOST_LEADS = 32, LONGEST_NAME = 40 };

// Everything has its place from the moment it is named for the first time, so that a line can name what comes further down.
typedef struct Named {
    char name[MOST_ACTIONS][LONGEST_NAME];
    bool is_told[MOST_ACTIONS];
    int count;
} Named;

typedef struct Book {
    Reading r;
    Memory *memory;
    Named actions, feet, areas;
    Action *action;
    FeetWays *ways;
    Area (*area)[2][2];
    unsigned corners_told[MOST_AREAS]; // a bit for each line
    int now;                           // which action, or which list of ways, the lines are about

    enum { ABOUT_NOTHING, ABOUT_FEET, ABOUT_ACTION } about;
} Book;

static int place_of(Named *n, int most, const char *name) // -1: there is no room for it
{
    for (int i = 0; i < n->count; ++i)
        if (!strcmp(n->name[i], name)) return i;
    if (n->count == most || strlen(name) >= LONGEST_NAME) return -1;
    strcpy(n->name[n->count], name);
    return n->count++;
}

static int begins_telling(Named *n, int most, const char *name) // -1: that was told already
{
    const int at = place_of(n, most, name);
    if (at < 0 || n->is_told[at]) return -1;
    n->is_told[at] = true;
    return at;
}

// ---- the ways of the feet ----

static bool read_sector(Said *s, const char *word, float turned, Sector *to)
{
    float four[4];
    if (s->count < 5 || strcmp(s->word[0], word) || !read_reals(&(Said){ s->word + 1, 4 }, 4, four)) return false;
    *to = (Sector){ .turned = turned, .low = four[0], .high = four[1], .least = four[2], .most = four[3] };
    s->word += 5;
    s->count -= 5;
    return true;
}

// way T: enter . . . ., stay . . . ., plays . . . ., after TICKS, or TICKS from WAY WAY
static bool read_way(Said s, FeetWay *w)
{
    float turned;
    if (!s.count || !read_reals(&(Said){ s.word, 1 }, 1, &turned)) return false;
    s = (Said){ s.word + 1, s.count - 1 };
    if (!read_sector(&s, "enter", turned, &w->enter) || !read_sector(&s, "stay", turned, &w->stay) ||
        !read_sector(&s, "plays", turned, &w->plays))
        return false;
    if (s.count < 2 || strcmp(s.word[0], "after") || !read_ticks(&(Said){ s.word + 1, 1 }, 1, &w->ticks)) return false;
    if (s.count == 2) return true;
    if (s.count < 6 || strcmp(s.word[2], "or") || !read_ticks(&(Said){ s.word + 3, 1 }, 1, &w->ticks_from_near) ||
        strcmp(s.word[4], "from"))
        return false;
    for (int i = 5; i < s.count; ++i) {
        int near;
        if (!read_ticks(&(Said){ s.word + i, 1 }, 1, &near) || near < 0 || near >= MOST_FEET_WAYS) return false;
        w->near |= 1u << near;
    }
    return true;
}

static bool add_way(Book *b, const Said *s)
{
    FeetWays *to = &b->ways[b->now];
    FeetWay *way = to->way ? (FeetWay *)to->way : keep(b->memory, MOST_FEET_WAYS, sizeof *way);
    if (!way || to->count == MOST_FEET_WAYS || !read_way(*s, &way[to->count])) return false;
    *to = (FeetWays){ way, to->count + 1 };
    return true;
}

// ---- areas ----

static bool read_area(Book *b, const Said *s) // NAME HAND COURT inner|outer x z, x z, x z, x z
{
    static const char *const HAND[] = { "right-handed", "left-handed" }, *const COURT[] = { "right-court", "left-court" },
                             *const EDGE[] = { "inner", "outer" };
    float at[2 * CORNERS];
    if (s->count != 4 + 2 * CORNERS) return false;
    const int area = place_of(&b->areas, MOST_AREAS, s->word[0]), hand = find_word(HAND, 2, s->word[1]),
              court = find_word(COURT, 2, s->word[2]), edge = find_word(EDGE, 2, s->word[3]);
    if (area < 0 || hand < 0 || court < 0 || edge < 0 || !read_reals(&(Said){ s->word + 4, 2 * CORNERS }, 2 * CORNERS, at))
        return false;
    Area *to = &b->area[area][hand][court];
    for (int i = 0; i < CORNERS; ++i) (edge ? to->outer : to->inner)[i] = (Spot){ at[2 * i], 0, at[2 * i + 1] };
    b->corners_told[area] |= 1u << (4 * hand + 2 * court + edge);
    return true;
}

// ---- actions ----

static const char *const SIGNAL_SPELLED[SIGNALS] = {
    [SIGNAL_MAY_WALK] = "may-walk",
    [SIGNAL_SERVE_STAYS_BACK] = "serve-stays-back",
    [SIGNAL_SERVE_COMES_IN] = "serve-comes-in",
    [SIGNAL_SERVED] = "served",
    [SIGNAL_READY] = "ready",
    [SIGNAL_READY_AGAIN] = "ready-again",
    [SIGNAL_AT_BASELINE] = "at-baseline",
    [SIGNAL_IN_FRONT] = "in-front",
    [SIGNAL_LEAVES_LINE] = "leaves-line",
    [SIGNAL_NEW_BALL] = "new-ball",
    [SIGNAL_STOP] = "stop",
    [SIGNAL_STEP] = "step",
    [SIGNAL_RUN] = "run",
    [SIGNAL_SMASH_FORE] = "smash-forehand",
    [SIGNAL_SMASH_BACK] = "smash-backhand",
    [SIGNAL_LEAVE_HIGH] = "pass-volley-right",
    [SIGNAL_LEAVE_LOW] = "pass-volley-left",
    [SIGNAL_OUT_FORE] = "pass-ball-right",
    [SIGNAL_OUT_BACK] = "pass-ball-left",
    [SIGNAL_LAST_FORE] = "last-forehand",
    [SIGNAL_LAST_BACK] = "last-backhand",
    [SIGNAL_SLOW_FORE] = "slow-forehand",
    [SIGNAL_SLOW_BACK] = "slow-backhand",
    [SIGNAL_VOLLEY_FORE] = "volley-forehand",
    [SIGNAL_VOLLEY_BACK] = "volley-backhand",
    [SIGNAL_SWINGS] = "swing",
    [SIGNAL_PLANT] = "plant",
    [SIGNAL_MISSES_AIR] = "miss",
    [SIGNAL_SWUNG] = "swung",
    [SIGNAL_POINT_OVER] = "point-over",
    [SIGNAL_FAST] = "fast",
    [SIGNAL_TURNED_BACK] = "turned-back",
    [SIGNAL_TURNED_TO_NET] = "turned-to-net",
};

static int signal_called(const char *word)
{
    for (int i = 0; i < SIGNALS; ++i)
        if (SIGNAL_SPELLED[i] && !strcmp(SIGNAL_SPELLED[i], word)) return i;
    return -1;
}

static bool add_lead(Book *b, Action *a, const Said *s) // when SIGNAL ACTION
{
    if (s->count != 2 || a->leads == MOST_LEADS) return false;
    const int signal = signal_called(s->word[0]), to = place_of(&b->actions, MOST_ACTIONS, s->word[1]);
    Lead *lead = a->lead ? (Lead *)a->lead : keep(b->memory, MOST_LEADS, sizeof *lead);
    if (signal < 0 || to < 0 || !lead) return false;
    lead[a->leads++] = (Lead){ signal, &b->action[to] };
    a->lead = lead;
    return true;
}

static bool read_thinks(const Said *s, Action *a)
{
    static const char *const PART[MIND_PARTS] = { "serves", "aims", "waits", "receives" };
    for (int i = 0; i < s->count; ++i) {
        const int part = find_word(PART, MIND_PARTS, s->word[i]);
        if (part < 0) return false;
        a->thinks[part] = true;
    }
    return s->count > 0;
}

// A request by its name; or by the sum of its name, where the name is lost.
static bool read_request(const char *word, uint32_t *to)
{
    char *end;
    *to = strncmp(word, "0x", 2) ? name_sum(word) : (uint32_t)strtoul(word, &end, 16);
    return true;
}

static bool read_fact(Book *b, Action *a, const char *what, const Said *s)
{
    static const char *const PACE[] = { "usual", "run", "last-steps", "push" };
    if (!strcmp(what, "when")) return add_lead(b, a, s);
    if (!strcmp(what, "thinks")) return read_thinks(s, a);
    if (!strcmp(what, "limit")) return a->has_limit = read_reals(s, 2, &a->worn_out);
    if (s->count != 1) return false;
    if (!strcmp(what, "clips")) return read_request(s->word[0], &a->request);
    if (!strcmp(what, "eases")) return read_flag(s, &a->eases);
    if (!strcmp(what, "settled")) return read_flag(s, &a->is_settled);
    if (!strcmp(what, "feet") || !strcmp(what, "begins")) {
        const int at = place_of(&b->feet, MOST_FEET, s->word[0]);
        if (at < 0) return false;
        *(what[0] == 'f' ? &a->ways : &a->first_ways) = &b->ways[at];
        return true;
    }
    if (!strcmp(what, "pace")) {
        const int by = find_word(PACE, 4, s->word[0]);
        a->pace_by = (PaceBy)by;
        return by >= 0;
    }
    if (!strcmp(what, "area")) {
        const int at = place_of(&b->areas, MOST_AREAS, s->word[0]);
        if (at < 0) return false;
        a->area = b->area[at];
        a->only_sideways = !strcmp(s->word[0], "serving");
        return true;
    }
    return false;
}

// ---- the file ----

static bool read_line(Book *b)
{
    const char *const what = b->r.w.word[0];
    const Said s = { b->r.w.word + 1, b->r.w.count - 1 };
    const bool begins_action = !strcmp(what, "action") && s.count == 1;
    if (b->about == ABOUT_ACTION && !begins_action) return read_fact(b, &b->action[b->now], what, &s);
    if (!strcmp(what, "area")) return read_area(b, &s);
    if (!strcmp(what, "way")) return b->about == ABOUT_FEET && add_way(b, &s);
    if (!begins_action && (strcmp(what, "feet") || s.count != 1)) return false;
    b->about = begins_action ? ABOUT_ACTION : ABOUT_FEET;
    b->now = begins_action ? begins_telling(&b->actions, MOST_ACTIONS, s.word[0])
                           : begins_telling(&b->feet, MOST_FEET, s.word[0]);
    return b->now >= 0;
}

static bool is_whole(const Book *b) // nothing is named that is not told
{
    const unsigned ALL_CORNERS = 0xFF;
    for (int i = 0; i < b->areas.count; ++i)
        if (b->corners_told[i] != ALL_CORNERS) return lacks(&b->r, b->areas.name[i], "has not all its corners");
    for (int i = 0; i < b->feet.count; ++i)
        if (!b->ways[i].count) return lacks(&b->r, b->feet.name[i], "has no ways");
    for (int i = 0; i < b->actions.count; ++i) {
        const Action *a = &b->action[i];
        if (!b->actions.is_told[i]) return lacks(&b->r, b->actions.name[i], "is missing");
        if (!a->request || !a->ways || !a->area) return lacks(&b->r, b->actions.name[i], "needs clips, feet and an area");
    }
    return true;
}

bool read_actions(Actions *to, Memory *memory, Text file, char trouble[LONGEST_TROUBLE])
{
    static Book b;
    b = (Book){ .r = begin_reading("actions.txt", file, trouble),
        .memory = memory,
        .action = keep(memory, MOST_ACTIONS, sizeof *b.action),
        .ways = keep(memory, MOST_FEET, sizeof *b.ways),
        .area = keep(memory, MOST_AREAS, sizeof *b.area) };
    if (!b.action || !b.ways || !b.area) return lacks(&b.r, "the computer", "has no memory left");
    to->serves = &b.action[place_of(&b.actions, MOST_ACTIONS, "stands-to-serve")];
    to->returns = &b.action[place_of(&b.actions, MOST_ACTIONS, "waits-for-serve")];
    for (Next is; (is = next_said(&b.r)) != NEXT_END;) {
        if (is == NEXT_BAD) return false;
        if (!read_line(&b)) return wrong(&b.r, "cannot be that");
    }
    if (!is_whole(&b)) return false;
    char (*names)[LONGEST_NAME] = keep(memory, (size_t)b.actions.count, sizeof *names);
    for (int i = 0; names && i < b.actions.count; ++i) b.action[i].name = strcpy(names[i], b.actions.name[i]);
    return true;
}
