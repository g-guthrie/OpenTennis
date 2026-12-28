// The ball in play, one tick at a time: struck, through the air, off the court, into the net or over its cord. Centimetres.
#ifndef GAME_FLY_H
#define GAME_FLY_H

#include "../player/body.h"
#include "shot.h"

typedef enum BallMode {
    BALL_IN,
    BALL_OUT,
    BALL_NET,
    BALL_LET_IN,
    BALL_LET_OUT,
    BALL_FRAMED,
    BALL_LET_IN_SEEN,
    BALL_LET_OUT_SEEN,
    BALL_OTHER
} BallMode; // SEEN: as the players see a let coming, without its cord

typedef struct Cord {
    float up, turn, speed_lost, spin_lost;
} Cord; // what the cord does to a let; degrees, and shares

typedef enum AtNet { NET_LETS_PASS, NET_STOPS, NET_HAS_CORD } AtNet;

typedef struct Struck {
    Spot from, to;
    float power, variation;
    bool is_mirrored;
    // A stroke of the new game (play/lab.h) brings its own; speed 0: it flies as its kind says
    float speed, lift;           // km/h, newtons
    float kicks;                 // so much steeper off the ground, 0.1: a tenth
    float faster;                // than its kind says: 0.1: a tenth
    float lower;                 // so much nearer to the cord, 0.1: a tenth
    float skids;                 // so much faster off the ground;
    float bends;                 // newtons to the side: outward, away from the middle of the court,
    float bends_more;            // of what its kind has,
    float kicks_aside;           // and so much more of it off the ground,
    float turns;                 // and radians more;
    float spin_stays, drags;     // of the spin after that; and so much more held up by the air
} Struck;

typedef struct Flight {
    Struck struck;
    Arc arc;       // as planned; its force goes on after the bounce
    int land_tick; // when it is down
    Spin spin;
    BallMode mode;
    AtNet at_net;
    bool touched_net;
    Spot at, before, speed; // speed: metres a second
    int bounces, tick;      // tick: since it was struck

    struct {
        Spot from, speed;
        int since;
    } way; // the arc it is on now

    int struck_at; // tick of the match
    Cord cord;
    float net_height, ball_radius;
    bool ignores_net; // a shot into the net is foreseen as if there were none
    bool is_new, is_on;
} Flight;

ShotFound flight_plan(Flight *b, const ShotKind *k, const ShotAsk *ask); // finds the time for the shot in b->struck
void flight_step(Flight *b, const ShotKind *k); // a new ball is only launched. k: the kind it left the racket with

Spot net_crossing(Spot from, Spot to, const Line *net_height); // where the line crosses the net, and the cord there
Spot past_net(Spot from, Spot to, float by);

// Moves the target until the ball crosses the net at ask->height.
void flight_cross_at(Flight *b, const ShotKind *k, const ShotAsk *ask, float by);

#endif
