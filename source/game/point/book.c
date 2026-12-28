#include "book.h"

static int off(int a, int b) { return a < b ? b - a : a - b; }

static int points_to_win(const CourtScore *s) { return s->is_tie_break ? 7 : 4; }

static int sets_won_before_last(const CourtScore *s) { return (s->most_sets - 1) / 2; }

static void find_chances(Book *b)
{
    const int *p = b->now.points, least = points_to_win(&b->now) - 1;
    for (int i = 0; i < 2; ++i) b->chances[i] = p[i] >= least && p[i] > p[!i] ? p[i] - p[!i] : 0;
}

static void find_takers(Book *b)
{
    const CourtScore *s = &b->now;
    for (int i = 0; i < 2; ++i) {
        if (!s->is_tie_break && !(s->games[i] >= s->games_to_win - 1 && s->games[i] > s->games[!i])) continue;
        b->takes_set[i] = true;
        if (s->sets[i] == sets_won_before_last(s)) b->takes_match[i] = true;
    }
}

typedef enum Pressure { PRESSURE_USUAL, PRESSURE_MORE, PRESSURE_CRITICAL } Pressure;

static Pressure pressure_of(const Book *b)
{
    const CourtScore *s = &b->now;
    const int server = s->server, together = s->points[0] + s->points[1];
    const bool is_level = off(b->breaks[0], b->breaks[1]) <= 1;
    if (s->is_tie_break) return together >= 9 ? PRESSURE_CRITICAL : together >= 5 ? PRESSURE_MORE : PRESSURE_USUAL;
    for (int i = 0; i < 2; ++i)
        if (b->chances[i] > 0 && (b->takes_set[i] || b->takes_match[i])) return PRESSURE_CRITICAL;
    if (b->chances[!server] > 0) return is_level ? PRESSURE_CRITICAL : PRESSURE_MORE;
    if (b->takes_set[0] || b->takes_set[1] || s->points[!server] >= 2) return PRESSURE_MORE;
    return (b->takes_match[0] || b->takes_match[1]) && is_level ? PRESSURE_MORE : PRESSURE_USUAL;
}

static void next_point(Book *b)
{
    find_chances(b);
    find_takers(b);
    b->is_critical = pressure_of(b) == PRESSURE_CRITICAL;
}

static void next_game(Book *b)
{
    for (int i = 0; i < 2; ++i) {
        b->chances[i] = 0;
        b->takes_set[i] = b->takes_match[i] = false;
    }
}

static void next_set(Book *b)
{
    for (int i = 0; i < 2; ++i) b->in_a_row[i] = b->breaks[i] = 0;
}

Book open_book(const CourtScore *s)
{
    Book b = { .now = *s, .leads = -1 };
    next_point(&b);
    return b;
}

BookChange turn_page(Book *b, const CourtScore *s, int winner)
{
    const CourtScore was = b->now;
    const BookChange c = winner < 0                                ? NOT_COUNTED
        : was.sets[0] + was.sets[1] != s->sets[0] + s->sets[1]     ? SET_OVER
        : was.games[0] + was.games[1] != s->games[0] + s->games[1] ? GAME_OVER
                                                                   : POINT_OVER;
    b->now = *s;
    next_point(b); // goes by the breaks from before the game that has just ended
    if (c == NOT_COUNTED) return c;
    ++b->points_played;
    ++b->in_a_row[winner];
    b->in_a_row[!winner] = 0;
    if (s->points[0] != s->points[1]) b->leads = s->points[0] < s->points[1];
    if (c == POINT_OVER) return c;
    if (winner != was.server) ++b->breaks[winner];
    if (s->is_over) return c; // nothing is made ready for another game
    next_game(b);
    if (c == SET_OVER) next_set(b);
    return c;
}

bool would_win_match(const CourtScore *s, int who)
{
    const int points = s->points[who] + 1, games = s->games[who] + 1;
    if (points < points_to_win(s) || points - s->points[!who] < 2) return false;
    if (!s->is_tie_break && (games < s->games_to_win || games - s->games[!who] < 2)) return false;
    return s->sets[0] + s->sets[1] == s->most_sets - 1 || (s->sets[who] + 1) * 2 > s->most_sets;
}
