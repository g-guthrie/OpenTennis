// The rules of tennis: points, games, sets, tie-breaks, whose serve it is and who plays at which end.
#ifndef GAME_SCORE_H
#define GAME_SCORE_H

#include <stdbool.h>

enum { MOST_SETS = 5 };

typedef struct Score {
    int points[2], sets[2], games[2][MOST_SETS];
    int set;                     // the one that is played; the last one once the match is over
    int most_sets, games_to_win; // of the match: 1, 3 or 5 sets; of a set: 6 or 3 games
    int first_server, first_far; // who begins to serve; who begins at the far end
    int tie_serves, tie_ends;    // how often the serve has changed within this set's tie-break, and the ends within all of them
    int server, far;
    bool tie_break;
    int winner; // -1 while the match goes on
} Score;

void score_start(Score *s, int most_sets, int games_to_win);
void score_point(Score *s, int winner);
int score_games(const Score *s, int who); // in this set

enum { SCORE_AHEAD = -1 }; // at deuce: the point after 40

int score_shown(const Score *s, int who); // 0, 15, 30, 40 or SCORE_AHEAD; in a tie-break the points themselves
Score score_turned(const Score *s);       // the same with the two players changed over
bool score_to_left_court(const Score *s); // the next point begins on the advantage side

#endif
