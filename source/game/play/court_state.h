// What a court is made of; for the files that play on it.
#ifndef GAME_COURT_STATE_H
#define GAME_COURT_STATE_H

#include "court.h"
#include "player.h"
#include "../point/book.h"

enum { TICK_UNKNOWN = 0x7FFFFFFF };

typedef enum PointPhase {
    PHASE_SERVE, // until the racket meets the ball
    PHASE_RALLY,
    PHASE_DECIDED, // the point is won, but goes on until that counts
    PHASE_OVER,    // until the next one begins
} PointPhase;

struct Court {
    Rules k;
    LiveStage *stage;
    Competitor who[2];
    Random dice;
    Flight foreseen;    // the ball as it was when its way was last worked out
    BallMode told_mode; // of the ball, as the players know it: a ball hit after the point is over tells nothing any more
    Spot landed;        // where the last ball was meant to land, noted at the end of the tick it was hit in
    bool is_clay;
    Lab lab;
    int tick; // of the point, 60 a second
    PointPhase phase;
    int serve_hit_at; // tick; TICK_UNKNOWN: not yet
    int turn;         // who has hit last, or has to serve
    float ball_speed; // km/h
    bool is_playing;  // a point has been played since these two came
    MatchNumbers numbers;
    BallNumbers ball_numbers;
    int server;
    bool to_left_court, second_serve, serve_under_way, serve_mark, is_decided, first_of_match;
    int winner;
    Ending why;
    AfterPoint after;
    void *keeper;
    Book book;
    bool has_counted;
    float thrill;
    int weight;
    bool was_careless; // of the point that is over: how it was to watch, 0 to 1, and how much that weighs, 0 to 3
    PointMemory memory;
    Flight ball;
    const ShotKind *kind;
    PlannedShot plan;
    int hitter, last_hitter; // hitter: whose ball it is; last_hitter: also when the next point has begun
    float ball_lift;
    int way_from; // of the ball's way: the lift of its spin, and when it began
    Forecast way;
    BallTicks ticks;
    Pieces pieces;
    Coming piece[LONGEST_WAY + 1];
    int bounces_at[2];
    float miss;
    int has_left, sent_by; // sent_by: 1 or 2, in the tick the ball leaves the racket
};

static inline Competitor *other_player(const Competitor *p) { return &p->court->who[!p->who]; }

static inline bool is_returner(const Competitor *p) { return p->court->serve_under_way && p->court->server != p->who; }

static inline bool is_server(const Competitor *p) { return p->court->serve_under_way && p->court->server == p->who; }

static inline bool has_turn(const Competitor *p) { return p->court->turn == p->who; } // his side hit last

static inline ShotKept *kept_shot(const Competitor *p) { return &p->court->memory.of[p->who].shot; }

static inline BallMeeting *meeting(const Competitor *p) { return &p->court->memory.of[p->who].met; }

// The shot in the air, and when whoever hit last meets the ball, or did.
static inline const ShotKept *coming_shot(const Competitor *p) { return &p->court->memory.of[p->court->hitter].shot; }

static inline const BallMeeting *other_hit(const Competitor *p) { return &p->court->memory.of[p->court->turn].met; }

// umpire.c
void court_ends(Competitor *p, Ending why, int tick); // he sees that it is over
bool court_judges(Competitor *p);                     // nothing is left to play for
void court_counts(Court *c);
void court_hit_from(Court *c, Spot at); // where the racket meets the ball, for the rules
CourtCall court_call(const Court *c);
bool is_first_fault(const Court *c);

// ball.c
void ball_goes_off(Court *c); // whatever leaves a racket in this tick, or passes the cord
void ball_flies(Court *c);

void court_sees_part(Competitor *p); // is he at the net, or at the baseline?

#endif
