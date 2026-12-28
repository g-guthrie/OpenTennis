#include "score.h"

#include <string.h>

static void begin_game(Score *s)
{
    s->tie_break = s->games[0][s->set] == s->games_to_win && s->games[1][s->set] == s->games_to_win;
}

static void wins_set(Score *s, int who)
{
    if (++s->sets[who] * 2 > s->most_sets || s->set == s->most_sets - 1)
        s->winner = who; // the last set stays on the board
    else {
        ++s->set;
        s->tie_serves = 0;
    }
}

static void wins_game(Score *s, int who)
{
    const int games = ++s->games[who][s->set], lead = games - s->games[!who][s->set];
    s->points[0] = s->points[1] = 0;
    if (s->tie_break || (games >= s->games_to_win && lead >= 2)) wins_set(s, who);
    if (s->winner < 0) begin_game(s);
}

// Counted from the first game on, every time.
static void find_server_and_ends(Score *s)
{
    int games = 0, changes = s->tie_ends;
    for (int i = 0; i <= s->set; ++i) {
        const int n = s->games[0][i] + s->games[1][i];
        games += n;
        changes += (n + 1) / 2; // after every odd game
    }
    s->server = s->first_server ^ ((s->tie_serves + games) & 1);
    s->far = s->first_far ^ (changes & 1);
}

void score_start(Score *s, int most_sets, int games_to_win)
{
    memset(s, 0, sizeof *s);
    s->most_sets = most_sets;
    s->games_to_win = games_to_win;
    s->winner = -1;
}

void score_point(Score *s, int who)
{
    enum { TO_GAME = 4, TO_TIE_BREAK = 7, LAST_POINT = 99 };

    if (s->winner >= 0) return;
    const int points = ++s->points[who], lead = points - s->points[!who];
    if (points >= (s->tie_break ? TO_TIE_BREAK : TO_GAME) && (lead >= 2 || (s->tie_break && points == LAST_POINT)))
        wins_game(s, who);
    const int played = s->points[0] + s->points[1];
    if (s->tie_break && played) {
        s->tie_ends += played % 6 == 0;
        s->tie_serves += played % 2;
    }
    if (s->winner < 0) find_server_and_ends(s);
}

int score_games(const Score *s, int who) { return s->games[who][s->set]; }

int score_shown(const Score *s, int who)
{
    static const int POINT[] = { 0, 15, 30, 40 };
    const int mine = s->points[who], other = s->points[!who];
    if (s->tie_break) return mine;
    return mine > 3 && mine > other ? SCORE_AHEAD : POINT[mine < 3 ? mine : 3];
}

bool score_to_left_court(const Score *s) { return (s->points[0] + s->points[1]) % 2 != 0; }

Score score_turned(const Score *s)
{
    Score t = *s;
    for (int i = 0; i < 2; ++i) {
        t.points[i] = s->points[!i];
        t.sets[i] = s->sets[!i];
        memcpy(t.games[i], s->games[!i], sizeof t.games[i]);
    }
    t.first_server = !s->first_server;
    t.first_far = !s->first_far;
    t.server = !s->server;
    t.far = !s->far;
    if (s->winner >= 0) t.winner = !s->winner;
    return t;
}
