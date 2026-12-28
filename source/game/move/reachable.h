// Which places on the ball's way a player can go for, which of them is best, and when they are close enough to stop.
#ifndef GAME_REACHABLE_H
#define GAME_REACHABLE_H

#include "chase.h"

typedef struct Coming {
    Spot at;
    int tick;
} Coming; // a place the ball comes through, in the world

typedef struct Pieces {
    int first[4], end[4], begin_of_all, end_of_all, count;
} Pieces; // by bounces before it, in `out`

typedef struct WayInPieces {
    const Coming *way;
    int first[4], last[4]; // of its places, by bounces before them
    float most_x, most_z;
} WayInPieces;

// The ball's way in steps of 8 ticks, for as long as it stays inside this much of the court. A piece is what lies between two
// bounces; it ends with its last tick. `out` has room for one more than `room`.
void reachable_pieces(Pieces *p, Coming *out, int room, const WayInPieces *w);

typedef struct Range {
    int first, last;
} Range;

typedef struct CloseBy {
    float ticks, reach, far;
} CloseBy;

// A player after a ball.
typedef struct Chase {
    const Coming *way; // the ball's, in the world
    int count, tick;
    Spot place, goal; // his, in his own view
    bool is_far;
} Chase;

bool ball_is_close(const CloseBy *c, const Chase *p);
// For the ball it takes the place as the player sees it, for the goal as it is in the world.
bool is_close_by(const CloseBy *c, const Chase *p);

// Close by, and not with the ball's line still between player and place; or at the same depth as the place anyway. All but the
// line in the world, that in the own view. (it measures both depths from the ball's line, which falls out)
typedef struct ComesFrom {
    Spot from;
    float heading;
} ComesFrom;

bool may_stop(const CloseBy *c, const Chase *p, const ComesFrom *line);

// Just before a volley: is there a stroke to play instead, later? People ask for it by pushing away from the net, the computer's
// players always look.
bool lets_it_through(Push push, bool is_human, bool is_far, bool has_swung, int ticks_to_ball);

// What a swing's timing starts from when the other side has hit.
typedef struct Timing {
    float pressed, let_go, ticks_to_ball, beside, speed;
} Timing;

Timing timing_at_start(Spot own, const Coming *way, const Spot *speeds, int count, int tick);

#endif
