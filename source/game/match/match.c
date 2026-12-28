#include "match.h"

#include <math.h>
#include <string.h>

enum { PAUSE = 130, SETS = 3, GAMES = 6 }; // PAUSE: ticks between two points

static void takes_view(Athlete *a, const CourtPlayer *p)
{
    int count;
    const Bone *bones = live_bones(p->body, &count);
    const Spot at = live_place(p->body);
    const float side = p->is_far ? -1.0f : 1.0f;
    a->now = *p;
    a->place = (Spot){ side * at.x, 0.0f, side * at.z };
    a->facing = p->is_far ? HALF_TURN : 0.0f;
    memcpy(a->bones, bones, (size_t)count * sizeof *bones);
}

// ---- the score, as the court asks for it ----

static CourtScore court_score(const Match *m)
{
    const Score *s = &m->score;
    CourtScore c = { .server = s->server,
        .far = s->far,
        .to_left_court = score_to_left_court(s),
        .second_serve = m->second_serve,
        .is_tie_break = s->tie_break,
        .games_to_win = s->games_to_win,
        .most_sets = s->most_sets,
        .is_over = s->winner >= 0 };
    for (int i = 0; i < 2; ++i) {
        c.points[i] = s->points[i];
        c.games[i] = score_games(s, i);
        c.sets[i] = s->sets[i];
        c.first_set[i] = s->games[i][0];
    }
    return c;
}

// A point is over; winner -1: it was a first fault or a let.
static CourtScore point_counts(void *keeper, int winner, CourtCall call)
{
    static const char *const CALL[] = { "", "Out", "Fault", "Net", "Let", "" };
    Match *m = keeper;
    m->call = call == CALL_FAULT && m->second_serve ? "Double fault" : CALL[call];
    if (winner < 0)
        m->second_serve = m->second_serve || call == CALL_FAULT;
    else {
        m->second_serve = false;
        score_point(&m->score, winner);
    }
    return court_score(m);
}

static void begin_point(Match *m)
{
    court_begins(m->court);
    m->phase = MATCH_READY;
    m->phase_ticks = 0;
    m->call = "";
}

static void begin_match(Match *m)
{
    score_start(&m->score, SETS, GAMES);
    m->second_serve = false;
    const CourtScore s = court_score(m);
    court_fresh(m->court, &s);
    for (int i = 0; i < 2; ++i) court_human(m->court, i, m->who[i].human);
    begin_point(m);
}

void match_tick(Match *m, const CourtPad pads[2])
{
    if (m->phase == MATCH_OVER && m->phase_ticks > PAUSE) {
        if (m->score.winner >= 0)
            begin_match(m);
        else
            begin_point(m);
    }
    ++m->phase_ticks;
    court_tick(m->court, pads);
    court_view(m->court, &m->view);
    const CourtView *v = &m->view;
    if (m->phase != MATCH_OVER) {
        if (v->phase == COURT_OVER) {
            m->phase = MATCH_OVER;
            m->phase_ticks = 0;
        } else
            m->phase = v->phase != COURT_SERVES ? MATCH_RALLY : v->serve_begun ? MATCH_TOSS : MATCH_READY;
    }
    for (int i = 0; i < 2; ++i) takes_view(&m->who[i], &v->who[i]);
    m->ball_place = spot_scale(v->ball, 0.01f);
}

static void comes_on(Athlete *a, const Entrant *e)
{
    a->name = e->name;
    a->is = e->is;
}

bool match_open(
    Match *m, const CourtFiles *files, const Entrant who[2], const bool human[2], unsigned seed, char trouble[LONGEST_TROUBLE])
{
    memset(m, 0, sizeof *m);
    if (!(m->court = court_open(files, who[0].is, who[1].is, seed, trouble))) return false;
    for (int i = 0; i < 2; ++i) {
        comes_on(&m->who[i], &who[i]);
        m->who[i].human = human[i];
        m->who[i].number = i + 1;
    }
    court_scores(m->court, point_counts, m);
    begin_match(m);
    court_view(m->court, &m->view);
    for (int i = 0; i < 2; ++i) takes_view(&m->who[i], &m->view.who[i]);
    return true;
}

void match_close(Match *m)
{
    court_close(m->court);
    m->court = NULL;
}

bool match_changes(Match *m, int who, const Entrant *e)
{
    if (!court_changes(m->court, who, e->is)) return false;
    comes_on(&m->who[who], e);
    return true;
}

void match_again(Match *m)
{
    if (m->score.winner >= 0)
        begin_match(m);
    else
        begin_point(m);
}

void match_restarts(Match *m) { begin_match(m); }

// ---- as the other one sees it ----

static Spot turned_place(Spot at) { return (Spot){ -at.x, at.y, -at.z }; }

Match match_turned(const Match *m)
{
    Match t = *m;
    CourtView *v = &t.view;
    for (int i = 0; i < 2; ++i) {
        Athlete *a = &t.who[i];
        *a = m->who[!i];
        a->place = turned_place(a->place);
        a->facing = i ? HALF_TURN : 0.0f;
        a->now.is_far = i != 0;
        v->who[i] = a->now;
    }
    t.score = score_turned(&m->score);
    t.ball_place = turned_place(m->ball_place);
    v->ball = turned_place(v->ball);
    v->hitter = !v->hitter;
    if (v->winner >= 0) v->winner = !v->winner;
    return t;
}

int match_parts(Match *m, MemoryPart *out)
{
    out[0] = (MemoryPart){ m, sizeof *m };
    return 1 + court_parts(m->court, out + 1);
}

unsigned match_mark(const Match *m)
{
    unsigned mark = 2166136261u;
    const void *const part[] = { &m->view.ball, m->who[0].bones, m->who[1].bones, &m->who[0].place, &m->who[1].place };
    const size_t size[] = { sizeof(Spot), sizeof m->who[0].bones, sizeof m->who[1].bones, sizeof(Spot), sizeof(Spot) };
    for (int i = 0; i < 5; ++i)
        for (size_t k = 0; k < size[i]; ++k) mark = (mark ^ ((const unsigned char *)part[i])[k]) * 16777619u;
    return mark;
}
