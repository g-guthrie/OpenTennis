#include "roster.h"
#include "../names.h"
#include "text.h"

#include <stdlib.h>
#include <string.h>

// ---- how good a rating of 0 to 100 is ----

// What the game works with goes from 0 to 1. Between two bends it rises evenly.
typedef struct Bend {
    float rating, skill;
} Bend;

static const Bend PLAIN[] = { { 30, 0.0f }, { 50, 0.2f }, { 80, 0.8f }, { 100, 1.0f } };
static const Bend RETURN[] = { { 30, 0.0f }, { 50, 0.3f }, { 80, 0.8f }, { 100, 1.0f } };
static const Bend GROUND_STROKE[] = { { 30, 0.0f }, { 60, 0.3f }, { 80, 0.75f }, { 100, 1.0f } };
static const Bend POWER[] = { { 30, 0.0f }, { 50, 0.3f }, { 75, 0.55f }, { 85, 0.75f }, { 100, 1.0f } };

static float skill_for(const Bend *b, float rating)
{
    if (rating <= b->rating) return b->skill;
    while (rating > b[1].rating) ++b; // the last bend is at 100, and no rating is higher
    const float rise = (b[1].skill - b->skill) / (b[1].rating - b->rating);
    return (rating - b->rating) * rise + b->skill;
}

typedef struct Rating {
    const char *name;
    const Bend *curve;
    size_t skill;
} Rating;

static const Rating RATING[8] = {
    { "serve", PLAIN, offsetof(PlayerWho, serve) },
    { "return", RETURN, offsetof(PlayerWho, receiving) },
    { "forehand", GROUND_STROKE, offsetof(PlayerWho, forehand) },
    { "backhand", GROUND_STROKE, offsetof(PlayerWho, backhand_skill) },
    { "volley", PLAIN, offsetof(PlayerWho, volley) },
    { "power", POWER, offsetof(PlayerWho, power) },
    { "speed", PLAIN, offsetof(PlayerWho, speed) },
    { "stamina", PLAIN, offsetof(PlayerWho, stamina) },
};

float roster_skill(const char *what, float rating)
{
    for (int i = 0; i < 8; ++i)
        if (!strcmp(what, RATING[i].name)) return skill_for(RATING[i].curve, rating);
    return 0.0f;
}

static void rate(PlayerWho *p, int which, float rating)
{
    float *skill = (float *)((char *)p + RATING[which].skill);
    *skill = skill_for(RATING[which].curve, rating);
}

// ---- words ----

typedef struct Word {
    const char *name;
    uint32_t means;
} Word;

static const Word SEX[] = { { "man", false }, { "woman", true }, { NULL, 0 } };
static const Word HAND[] = { { "right", false }, { "left", true }, { NULL, 0 } };
static const Word BACKHAND[] = { { "one-handed", NAME_1H }, { "two-handed", NAME_2H }, { NULL, 0 } };
static const Word TEMPER[] = { { "calm", TEMPER_CALM }, { "usual", TEMPER_USUAL }, { "fiery", TEMPER_FIERY }, { NULL, 0 } };
static const Word COMPUTER[] = { // how the computer plays him
    { "all-rounder", NAME_AI_STYLE_ALL_ROUNDER }, { "attacks-from-the-baseline", NAME_AI_STYLE_BASELINE_ATTACKER },
    { "defends-from-the-baseline", LOST_BASELINE_DEFENDER }, { "serves-and-volleys", NAME_AI_STYLE_SERVE_AND_VOLLEY }, { NULL, 0 }
};

// These are known by the sum of their names.
static const char *const MOVES_OF[] = { "Federer", "Nadal", "Default", "Djokovic", "Ivanovic", "Jankovic", "Williams", "Safina",
    "Agassi", "Murray", "Sampras", "Roddick", "Pro", "Henin", "Default2", "Courier", "Wozniacki", NULL };
static const char *const TALENT[] = { "BrutalVolley", "Amazing1stVolley", "ApproachShotsExpert", "BetterOnLongRallies",
    "CrushingPassingShot", "DieselHardHitter", "DieselReturner", "DieselServer", "DropShotArtist", "Fatality", "FocusService",
    "HighlyFlammable", "InsideOutMaster", "InstantRocket", "LowVolleySpecialist", "PassingShotSniper", "PoisonedSlices",
    "PowerfulShotCounter", "ReachSwingsExpert", "ReturnServeCounter", "SemiVolleyKing", "ServeStickBerserker", "SliceInvasion",
    "SmellOfBlood", "SpectacularVolleys", "SpinServeMaster", "TenaciousCockroach", "TopSpinInvasion", "VolleyShotsArtist",
    "WrongFootExpert", NULL };

static bool look_up_sum(const char *const *list, const char *name, uint32_t *sum)
{
    for (; *list; ++list)
        if (!strcmp(*list, name)) {
            *sum = name_sum(name);
            return true;
        }
    return false;
}

static bool look_up(const Word *list, const char *name, uint32_t *means)
{
    for (; list->name; ++list)
        if (!strcmp(list->name, name)) {
            *means = list->means;
            return true;
        }
    return false;
}

// "never", or any of on-serves on-hard-shots when-stretched.
static bool read_grunts(PlayerWho *p, const Words *w)
{
    if (w->count == 2 && !strcmp(w->word[1], "never")) return true;
    for (int i = 1; i < w->count; ++i) {
        if (!strcmp(w->word[i], "on-serves"))
            p->grunts_on_serves = true;
        else if (!strcmp(w->word[i], "on-hard-shots"))
            p->grunts_on_hard_shots = true;
        else if (!strcmp(w->word[i], "when-stretched"))
            p->grunts_when_stretched = true;
        else
            return false;
    }
    return true;
}

// One line about a player: what it is about, and the word or words after it.
static bool read_fact(PlayerWho *p, const Words *w)
{
    const char *what = w->word[0], *value = w->word[1];
    uint32_t means;
    float number;
    if (w->count < 2) return false;
    if (!strcmp(what, "talents")) {
        if (w->count > 4) return false;
        for (int i = 1; i < w->count; ++i)
            if (!look_up_sum(TALENT, w->word[i], &p->talent[i - 1])) return false;
        return true;
    }
    if (!strcmp(what, "grunts")) return read_grunts(p, w);
    if (w->count > 2) return false;
    if (!strcmp(what, "voice")) return read_number(value, 1, 3, &number) && (p->voice = (int)number, true);
    for (int i = 0; i < 8; ++i)
        if (!strcmp(what, RATING[i].name)) return read_number(value, 0, 100, &number) && (rate(p, i, number), true);
    if (!strcmp(what, "height")) return read_number(value, 100, 250, &number) && (p->height = (int)number, true);
    if (!strcmp(what, "sex")) return look_up(SEX, value, &means) && (p->is_woman = means, true);
    if (!strcmp(what, "plays-with")) return look_up(HAND, value, &means) && (p->is_left = means, true);
    if (!strcmp(what, "backhand-is")) return look_up(BACKHAND, value, &p->backhand);
    if (!strcmp(what, "computer")) return look_up(COMPUTER, value, &p->computer_style);
    if (!strcmp(what, "temper")) {
        if (!look_up(TEMPER, value, &means)) return false;
        p->temper = (TemperOf)means;
        p->behaviour = means == TEMPER_FIERY;
        return true;
    }
    if (!strcmp(what, "swings-like")) return look_up_sum(MOVES_OF, value, &p->style);
    if (!strcmp(what, "serves-like")) return look_up_sum(MOVES_OF, value, &p->serve_style);
    if (!strcmp(what, "returns-like")) return look_up_sum(MOVES_OF, value, &p->return_style);
    if (!strcmp(what, "reacts-like")) return look_up_sum(MOVES_OF, value, &p->reaction_style);
    return false;
}

static bool is_complete(const PlayerWho *p)
{
    return p->height && p->voice && p->backhand && p->computer_style && p->style && p->serve_style && p->return_style &&
        p->reaction_style;
}

bool read_roster(Roster *r, const char *text, size_t size)
{
    const char *end = text + size;
    Words w;
    *r = (Roster){ 0 };
    for (int line = 1; text < end; ++line) {
        r->bad_line = line;
        if (!(text = next_line(&w, text, end))) return false;
        if (!w.count) continue;
        if (!strcmp(w.word[0], "player")) {
            if (w.count != 2 || strlen(w.word[1]) >= LONGEST_NAME || r->count == MOST_PROS) return false;
            if (r->count && !is_complete(&r->who[r->count - 1])) return false;
            strcpy(r->name[r->count++], w.word[1]);
        } else if (!r->count || !read_fact(&r->who[r->count - 1], &w))
            return false;
    }
    if (!r->count || !is_complete(&r->who[r->count - 1])) return false;
    r->bad_line = 0;
    return true;
}
