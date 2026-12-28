#include "sounds.h"

#include "../names.h"
#include "../play/who.h"
#include "../swing/press.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { LONGEST = 40 };

// Its own dice: the game's must not notice that anybody listens.
static float chance(Sounds *s)
{
    s->dice = s->dice * 1664525u + 1013904223u;
    return (float)(s->dice >> 8) / 16777216.0f;
}

// ---- where on the court: x runs away from us, z to the left; cm ----

static float from_far(float loud, float x)
{
    const float HALF_COURT = 1200.0f, FAR = 0.55f; // so loud is what happens at the far end
    return loud * (between(1.0f, FAR, within(0.5f + 0.5f * x / HALF_COURT, 0.0f, 1.0f)));
}

static void plays_at(const char *name, float loud, float x, float z)
{
    const float EDGE = 1000.0f, WIDE = 0.5f;
    sound_plays(name, from_far(loud, x), within(-z / EDGE, -1.0f, 1.0f) * WIDE);
}

static void plays_by(const char *name, float loud, const Athlete *a) { plays_at(name, loud, a->place.x, a->place.z); }

// ---- the ball ----

static int step_of(float x, const float *steps, int count) // 1: below all of them
{
    int i = 0;
    while (i < count && x >= steps[i]) ++i;
    return i + 1;
}

static void racket_hits(const CourtView *v, const Athlete *a, bool is_serve)
{
    static const float RALLY[] = { 0.2f, 0.4f, 0.6f, 0.8f }, SERVE[] = { 0.4f, 0.7f };
    char name[LONGEST];
    if (v->off_frame) return plays_by("racket-frame", 1.0f, a);
    if (v->shot_kind == DROP_SHOT) return plays_by("racket-drop", 1.0f, a);
    const char *family = v->shot_kind == SLICE ? "slice" : v->shot_kind == TOPSPIN || v->shot_kind == LOB ? "topspin" : "flat";
    const int strength = is_serve ? step_of(v->shot_power, SERVE, 2) + 2 : step_of(v->shot_power, RALLY, 4);
    snprintf(name, sizeof name, "racket-%s-%d", family, strength);
    plays_by(name, 1.0f, a);
}

static float length_of(Spot a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }

static void ball_bounces(Spot at, Spot way) // way: of the tick before, cm
{
    static const float STEEP[] = { 0.30f, 0.45f }, SPEED[] = { 40.0f, 55.0f, 75.0f }; // of the way down; km/h
    static const char *const ANGLE[] = { "", "low", "middle", "high" };
    const float KMH = 2.16f, moves = length_of(way);
    char name[LONGEST];
    if (moves < 0.1f) return;
    snprintf(name, sizeof name, "bounce-%s-%d", ANGLE[step_of(-way.y / moves, STEEP, 2)], step_of(moves * KMH, SPEED, 3));
    plays_at(name, 1.0f, at.x, at.z);
}

static void ball_is_heard(Sounds *s, const Match *m)
{
    const float NEAR_GROUND = 20.0f, HARD = 11.6f; // cm; cm a tick: 25 km/h
    const CourtView *v = &m->view, *was = &s->before;
    const Spot at = v->ball, way = { at.x - was->ball.x, at.y - was->ball.y, at.z - was->ball.z };
    for (int i = 0; i < 2; ++i)
        if (v->who[i].struck) {
            racket_hits(v, &m->who[i], !s->hits);
            ++s->hits;
            s->on_cord_told = false;
        }
    const bool meets_net = v->on_cord && !s->on_cord_told && at.x * was->ball.x <= 0.0f && !v->in_hand;
    if (meets_net) {
        plays_at(length_of(s->ball_way) < HARD ? "net-soft" : "net-hard", 1.0f, 0.0f, at.z);
        s->on_cord_told = true;
    } else if (v->in_hand ? at.y < NEAR_GROUND && s->ball_way.y < 0.0f && way.y > 0.0f
                          : v->bounces > was->bounces) // he bounces it before he serves
        ball_bounces(at, s->ball_way);
    s->ball_way = way;
}

// ---- feet ----

// A foot that comes down fast and stands: a step.
static void foot_is_heard(Sounds *s, const Athlete *a, Foot *f, Spot at, bool is_clay)
{
    const float STANDS = 60.0f, STEPS = 220.0f, RUNS = 900.0f, BRAKES = 700.0f, TICKS = 60.0f; // cm a second
    const float x = at.x - f->at.x, z = at.z - f->at.z, speed = sqrtf(x * x + z * z) * TICKS;
    f->at = at;
    if (speed > f->fastest) f->fastest = speed;
    if (speed > STANDS) return;
    if (f->fastest > STEPS) {
        const float loud = within(f->fastest / RUNS, 0.3f, 1.0f);
        plays_by("step", loud, a);
        if (f->fastest > BRAKES && !is_clay && chance(s) < 0.12f) plays_by("squeak", loud, a);
    }
    f->fastest = 0.0f;
}

static void feet_are_heard(Sounds *s, const Match *m, bool is_clay)
{
    for (int i = 0; i < 2; ++i)
        for (int k = 0; k < 2; ++k) {
            const Spot place = live_place(m->view.who[i].body), foot = live_foot(m->view.who[i].body, k != 0),
                       at = { place.x + foot.x, 0.0f, place.z + foot.z };
            if (s->has_feet)
                foot_is_heard(s, &m->who[i], &s->foot[i][k], at, is_clay);
            else
                s->foot[i][k] = (Foot){ .at = at };
        }
    s->has_feet = true;
}

// ---- what the movements themselves are marked with, and the voices ----

static void voice(const Athlete *a, const char *what)
{
    char name[LONGEST];
    snprintf(name, sizeof name, "%s-%d-%s", a->is->is_woman ? "woman" : "man", a->is->voice, what);
    plays_by(name, 1.0f, a);
}

static void player_is_heard(const Sounds *s, const CourtView *v, const Athlete *a, bool is_clay)
{
    static const struct {
        unsigned cue;
        const char *sound, *on_clay;
    } MARKS[] = { { NAME_STOMP, "stomp", "stomp" }, { NAME_HEAVY_STOMP, "hard-stomp", "hard-stomp" },
        { NAME_SLIDE, "slide", "clay-slide" }, { NAME_DIVE, "dive", "dive" },
        { NAME_RACKET_SMASH, "racket-thrown", "racket-thrown" } };

    const float POWERFUL = 0.7f;
    const Live *body = a->now.body;
    for (size_t i = 0; i < sizeof MARKS / sizeof *MARKS; ++i)
        if (live_passed(body, MARKS[i].cue)) plays_by(is_clay ? MARKS[i].on_clay : MARKS[i].sound, 1.0f, a);
    if (live_passed(body, NAME_EOP_VICTORY_GRUNT)) voice(a, "joy");
    if (live_passed(body, NAME_EOPF_RUSTRATION_GRUNT)) voice(a, "rage");
    if (a->is->grunts_when_stretched && live_passed(body, NAME_EFFORT)) voice(a, "effort");
    if (!a->now.struck) return;
    if (s->hits == 1 ? a->is->grunts_on_serves : a->is->grunts_on_hard_shots && v->shot_power > POWERFUL) voice(a, "shot");
}

// ---- the crowd ----

static void crowd_is_heard(Sounds *s, const Match *m)
{
    const float EACH_HIT = 0.07f, HARD_HIT = 0.05f, FADES = 0.004f, PATIENCE = 0.35f; // up to there nobody makes a sound
    const CourtView *v = &m->view;
    const bool plays = m->phase == MATCH_RALLY && v->phase == COURT_RALLIES;
    for (int i = 0; i < 2; ++i)
        if (v->who[i].struck)
            s->excitement = within(s->excitement + EACH_HIT + (v->shot_power > 0.8f ? HARD_HIT : 0.0f), 0.0f, 1.0f);
    if (!plays) s->excitement = within(s->excitement - FADES, 0.0f, 1.0f);
    sound_goes_on("crowd-excited", within((s->excitement - PATIENCE) / (1.0f - PATIENCE), 0.0f, 1.0f));
    sound_goes_on("crowd-murmurs", m->phase == MATCH_OVER ? 0.5f : m->phase == MATCH_READY ? 0.35f : 0.12f);
    sound_goes_on("surroundings", 1.0f);
}

static void crowd_shouts(Sounds *s, const Match *m) // between two points, now and then
{
    const float SOME = 0.35f, FOR_SOMEBODY = 0.5f;
    char name[LONGEST];
    if (chance(s) > SOME) return;
    if (chance(s) > FOR_SOMEBODY) return sound_plays("crowd-shouts", 0.8f, chance(s) - 0.5f);
    int length = snprintf(name, sizeof name, "crowd-calls-%s", m->who[chance(s) < 0.5f].name);
    for (int i = 0; i < length && name[i]; ++i) name[i] = (char)tolower((unsigned char)name[i]);
    sound_plays(name, 0.8f, chance(s) - 0.5f);
}

// How much the point was worth: 1 to 4.
static int applause_for(const Sounds *s, const CourtView *v)
{
    const bool was_won = v->call == CALL_NONE || v->call == CALL_MISSED; // not given away
    return 1 + was_won + (s->hits >= 6) + (s->hits >= 12);
}

static void crowd_judges(Sounds *s, const CourtView *v)
{
    char name[LONGEST];
    if (v->winner < 0) return sound_plays("sigh-1", 0.35f, 0.0f);
    const int level = applause_for(s, v);
    snprintf(name, sizeof name, "applause-%d", level);
    sound_plays(name, 0.35f + 0.12f * (float)level, 0.0f);
    if (level >= 3) {
        snprintf(name, sizeof name, "cheer-%d", level - 1);
        sound_plays(name, 0.7f, 0.0f);
    } else if (level == 1)
        sound_plays("sigh-2", 0.4f, 0.0f);
}

// ---- the umpire and the judges ----

static void says_name(const Match *m, int who, const char *where)
{
    char name[LONGEST];
    const int length = snprintf(name, sizeof name, "name-%s-%s", m->who[who].name, where);
    for (int i = 0; i < length && name[i]; ++i) name[i] = (char)tolower((unsigned char)name[i]);
    sound_says(name, 0.0f);
}

static void says(float after, const char *form, int a, int b)
{
    char name[LONGEST];
    snprintf(name, sizeof name, form, a, b);
    sound_says(name, after);
}

static void says_points(const Match *m, float after)
{
    static const int CALLED[] = { 0, 15, 30, 40 };
    const Score *n = &m->score;
    const int serves = n->points[n->server], receives = n->points[!n->server], leads = n->points[1] > n->points[0];
    if (n->tie_break) {
        if (serves == receives) return says(after, "tie-%d-all", serves, 0);
        says(after, "tie-begin-%d", n->points[leads], 0);
        says(0.0f, "tie-end-%d", n->points[!leads], 0);
        return says_name(m, leads, "end");
    }
    if (serves < 4 && receives < 4 && serves + receives < 6) return says(after, "points-%d-%d", CALLED[serves], CALLED[receives]);
    if (serves == receives) return sound_says("points-deuce", after);
    sound_says("points-advantage", after);
    says_name(m, leads, "end");
}

static void says_standing(const Match *m, const char *what, int near, int far) // who leads in games, or in sets
{
    char form[LONGEST];
    if (near == far) {
        snprintf(form, sizeof form, "%s-%%d-all", what);
        return says(0.0f, form, near, 0);
    }
    const int leads = far > near;
    snprintf(form, sizeof form, "%s-leads-%%d-%%d", what);
    says_name(m, leads, "begin");
    says(0.0f, form, leads ? far : near, leads ? near : far);
}

static void says_score(const Sounds *s, const Match *m)
{
    const float WAITS = 0.7f; // for the first applause, seconds
    const Score *now = &m->score, *was = &s->score;
    const int set = was->set, winner = m->view.winner;
    const bool won_game = now->games[winner][set] > was->games[winner][set], won_set = now->sets[winner] > was->sets[winner];
    if (!won_game) return says_points(m, WAITS);
    if (now->winner >= 0) {
        sound_says("sets-match", WAITS);
        says_name(m, winner, "end");
        for (int i = 0; i <= now->set; ++i) says(0.0f, "sets-%d-%d", now->games[winner][i], now->games[!winner][i]);
    } else if (won_set) {
        says(WAITS, "sets-won-%d", set + 1, 0);
        says_name(m, winner, "end");
        says(0.0f, "sets-%d-%d", now->games[winner][set], now->games[!winner][set]);
        says_standing(m, "sets", now->sets[0], now->sets[1]);
    } else {
        sound_says("games-game", WAITS);
        says_name(m, winner, "end");
        says_standing(m, "games", now->games[0][set], now->games[1][set]);
        if (now->tie_break) sound_says("games-tie-break", 0.0f);
    }
}

static void judges_are_heard(const Sounds *s, const Match *m)
{
    const CourtView *v = &m->view;
    if (v->call == s->before.call) return;
    if (v->call == CALL_OUT) sound_plays("judge-out", 1.0f, 0.0f);
    if (v->call == CALL_FAULT) sound_plays("judge-fault", 1.0f, 0.0f);
}

static void point_is_over(Sounds *s, const Match *m)
{
    crowd_judges(s, &m->view);
    if (m->view.call == CALL_LET)
        sound_says(m->second_serve ? "points-let-second" : "points-let-first", 0.3f);
    else if (m->view.winner >= 0)
        says_score(s, m);
}

static void point_begins(Sounds *s, const Match *m)
{
    static const char *const FADES[] = { "applause-1", "applause-2", "applause-3", "applause-4" };
    for (int i = 0; i < 4; ++i) sound_fades(FADES[i]);
    if (m->view.winner >= 0 || !s->hits) crowd_shouts(s, m);
    s->hits = 0;
    s->on_cord_told = false;
    s->has_feet = false; // they stand somewhere else now
}

// ---- a tick ----

void sounds_begin(Sounds *s, const Match *m)
{
    const unsigned dice = s->dice ? s->dice : 1;
    *s = (Sounds){ .before = m->view, .score = m->score, .phase = m->phase, .dice = dice };
}

void sounds_tick(Sounds *s, const Match *m, bool is_clay)
{
    ball_is_heard(s, m);
    if (m->phase == MATCH_READY && s->phase == MATCH_OVER) point_begins(s, m);
    feet_are_heard(s, m, is_clay);
    for (int i = 0; i < 2; ++i) player_is_heard(s, &m->view, &m->who[i], is_clay);
    judges_are_heard(s, m);
    crowd_is_heard(s, m);
    if (m->phase == MATCH_OVER && s->phase != MATCH_OVER) point_is_over(s, m);
    s->phase = m->phase;
    s->score = m->score;
    s->before = m->view;
}
