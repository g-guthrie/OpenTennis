// A point of tennis: two players, a ball, and the order in which everything has its turn.
// Whoever shows the game, keeps the score or holds the buttons needs only what is in this file.
#ifndef GAME_COURT_H
#define GAME_COURT_H

#include "../memory_part.h"
#include "../player/live.h"
#include "../point/book.h"
#include "rule_files.h"
#include "lab.h"

#include <stddef.h>

typedef struct Court Court;

typedef struct CourtFiles {
    LiveFiles players;
    RuleFiles rules;
} CourtFiles;

typedef struct CourtPad {
    float right, up;
    bool flat, topspin, slice, lob, drop, to_net, to_baseline;
} CourtPad;

typedef enum CourtPhase { COURT_SERVES, COURT_RALLIES, COURT_DECIDED, COURT_OVER } CourtPhase;

typedef enum CourtCall { CALL_NONE, CALL_OUT, CALL_FAULT, CALL_IN_NET, CALL_LET, CALL_MISSED } CourtCall;

typedef struct CourtPlayer { // of one player, for the picture
    const Live *body;
    bool is_far; // he sees the court turned round
    bool serves;
    bool asks;         // a shot is under way
    bool struck;       // the ball leaves his racket in this tick
    bool aims;         // a serve, or a ground stroke he has a place for
    bool lets_go;      // the button came up in this tick, or nothing comes of it
    float charge;      // 0 to 1
    float red_from;    // the charge is one he has to earn (lab.h), and its ring closes here; 0: as in the original
    bool is_very_good; // the timing, in the new game
    float timing;      // -1 early to 1 late
    float vigor, stamina;
} CourtPlayer;

typedef struct CourtView { // for somebody who stands behind the first player: the court turned round from how it is played on
    CourtPhase phase;
    CourtCall call;
    int winner; // -1 for a let or a first fault
    int tick, hitter;
    Spot ball;        // cm, in the world
    float ball_speed; // km/h
    int bounces;      // of the ball that flies
    bool on_cord;     // it is going into the net, or over its cord
    bool in_hand;
    bool serve_begun; // the server is in the motion of his serve
    float miss;       // cm between racket and ball at the last contact
    int shot_kind;    // of the last shot: enum Kind
    float shot_power; // 0 to 1
    bool off_frame;
    CourtPlayer who[2];
} CourtView;

typedef struct ShotNote { // of the last shot of a player, for whoever wants to know how it came about
    int count;            // of his shots so far
    int tick;             // of the point
    int kind;             // enum Kind
    bool is_serve, is_return, is_volley, is_smash, is_power;
    int ticks_there_were; // from the other one's hit to this one
    int ticks_held;       // the button
    float loaded;         // the meter; of a tapped shot 0
    float pace;           // how fast he moved when he let go, m/s
    float from_height;    // cm, where the racket met it
    float speed;          // km/h, off the racket
    float over_net;       // cm
    float lift;           // of its spin, newtons
    float timing;         // -1 early to 1 late
    float quality;        // 0 to 1
    float window;         // ticks in which it would have been perfect; 0 or less: nobody could
    float suits;          // how much of its speed the height left it, 0 to 1
    float borrowed;       // of the other one's speed, km/h
    float deep;           // cm from the net to where it comes down,
    float aside;          // and from the middle of the court, to the right as he sees it above 0
    int fate;             // 0 in, 1 out, 2 net, 3 a let
} ShotNote;

const ShotNote *court_note(const Court *c, int who);

struct PlayerWho;
// Somebody else plays on for him, rested; the point has to begin again. is: has to stay
bool court_changes(Court *c, int who, const struct PlayerWho *is);
// The one near the camera, the one across the net; both have to stay. NULL: a file is damaged, and trouble says which.
Court *court_open(
    const CourtFiles *f, const struct PlayerWho *near, const struct PlayerWho *far, unsigned seed, char trouble[LONGEST_TROUBLE]);
void court_close(Court *c);
void court_filled(Court *c, size_t size);           // so much of the recordings has arrived; 0: all
void court_human(Court *c, int who, bool is_human); // the pad, or the computer: from the next point on
void court_assists(Court *c, int who, bool yes);    // a person sets off for the ball by himself once the other one has hit
void court_plays(Court *c, const Lab *l);           // the new game, or if it is not on the original; from now on
// A shot of it as it would fly, with nobody there: its way until the second bounce, tick by tick, cm. He who hits it stands at x < 0.
int court_lab_flight(
    const Court *c, int shot, LabAim aim, Spot from, const LabStrike *how, LabFlight *f, LabCluster *to, Spot *points, int most);
void court_clay(Court *c, bool is_clay); // on clay players may slide into a shot. The ball bounces the same everywhere
void court_begins(Court *c);             // the next point, by the score that stands
// Asked in the tick a point counts: the score from then on. winner: -1 for a let or a first fault.
typedef CourtScore (*AfterPoint)(void *keeper, int winner, CourtCall call);
void court_scores(Court *c, AfterPoint after, void *keeper);
void court_fresh(Court *c, const CourtScore *s); // a new match
void court_tick(Court *c, const CourtPad pads[2]);
void court_view(const Court *c, CourtView *v);
int court_parts(Court *c, MemoryPart *out); // what changes in it while it is played: how many (memory_part.h)

#endif
