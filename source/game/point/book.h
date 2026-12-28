// What a match remembers from point to point: how it stands, who is on a run, who has a chance to take a game. The rules of
// scoring are not here; whoever keeps the score hands it over before each point.
#ifndef GAME_BOOK_H
#define GAME_BOOK_H

#include <stdbool.h>

typedef struct CourtScore { // as the next point begins
    int server, far;        // far: who plays at the end where x is below 0
    bool to_left_court, second_serve, is_tie_break;
    int points[2], games[2], sets[2]; // points: 0, 1, 2, 3 for 0, 15, 30, 40; games: of this set
    int first_set[2];                 // games
    int games_to_win, most_sets;      // games_to_win: a set
    bool is_over;                     // the match
} CourtScore;

typedef enum BookChange { NOT_COUNTED, POINT_OVER, GAME_OVER, SET_OVER } BookChange; // a fault, or a let, does not count

typedef struct Book {
    CourtScore now;
    int points_played, in_a_row[2], breaks[2],
        chances[2]; // in_a_row: points; breaks: games won against the serve, in this set; chances: points he has to take the game
    bool takes_set[2], takes_match[2]; // with this game
    bool is_critical;                  // the next point is one to win
    int leads;                         // in points; while they are level, and after a game, who did last; -1: nobody yet
} Book;

Book open_book(const CourtScore *s);
BookChange turn_page(Book *b, const CourtScore *s, int winner); // winner: of the point that is over; -1: it did not count
bool would_win_match(const CourtScore *s, int who);             // with this point

#endif
