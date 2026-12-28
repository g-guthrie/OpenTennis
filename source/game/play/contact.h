// How the ball and the racket come together in the new game (lab.h): what makes a ball hard, and what bad timing costs. A ball is judged by
// how it flies and never by the name of the shot it was.
#ifndef GAME_CONTACT_H
#define GAME_CONTACT_H

#include "../math/spot.h"

typedef enum Hands { FOREHAND, ONE_HANDED, TWO_HANDED } Hands;

typedef struct Contact {
    Hands hands;
    float skill;              // his rating for this side, 0 to 1
    float speed, rises, lift; // of the ball: km/h, m/s, and newtons, below 0 for topspin
    float height;             // of the ball, as a share of his own
    float ticks_there_were;   // since the other one hit it
    float after_bounce;       // ticks
    float stretch, stumbles;  // 0 to 1; stumbles: he goes backwards, or was wrong-footed
    float vigor;              // 0 to 1
    float came;               // how far aside it comes for each cm along
} Contact;

typedef enum Trial { // the first two are the time he has, the next five the ball, then his body and his strength
    FAST,
    RUSHED,
    CLIMBING,
    DROPPING,
    WITH_TOPSPIN,
    WITH_SLICE,
    EARLY,
    STRETCHED,
    UNBALANCED,
    TIRED,
    TRIALS
} Trial;

typedef struct Trials {
    float is[TRIALS];
} Trials; // 0 easy to 1 as hard as it gets

Trials trials_of(const Contact *c);

typedef struct Window {
    float perfect, very_good, good, poor, worst;
} Window; // ticks to either side; perfect below 0: nobody could

float timing_costs(const Window *w, float ticks_off); // 0 for a perfect hit to 1; it grows evenly, without a step

float runs_wrong_way(Spot runs, Spot to_ball); // 0 to 1; m/s, and cm

#endif
