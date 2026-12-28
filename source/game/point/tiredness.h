// How tired a player is. Running and hard hitting wear them out during a point. Between points they come back to a ceiling,
// and that sinks when points end worn out again and again. What a point's end makes of it holds from the next point on.
#ifndef GAME_TIREDNESS_H
#define GAME_TIREDNESS_H

#include "../math/spot.h"

typedef enum Rest { REST_POINT, REST_GAME, REST_SET } Rest; // what has just ended

typedef struct Tiredness {
    float vigor;                     // 1 fresh, 0 worn out. This is what the rest of the game asks for
    float ran, struck_hard, strokes; // what this point has cost so far, by its three causes
    float carried;                   // brought along from the points before
    float cost;                      // of this point
    float all;                       // the whole match
    float recovery;                  // 1 at first, less in a long match: then the player holds less
    float holds, ceiling;            // half of what a player can take before being worn out; the most a rest gives back
    float reserve;                   // 0 to 5. Under 5 not everything comes back between points
    float most;                      // half of what a whole match may cost
    unsigned counted;                // labels of effort that the playing take has been charged for
} Tiredness;

// The labels on a take that say what it costs: bits of its trait "Effort".
enum { EFFORT_LOW = 1, EFFORT_MEDIUM = 2, EFFORT_HIGH = 4, EFFORT_RECOVER = 8 };

typedef struct Exertion {
    Spot place, in_10, in_20; // where the body is, and where it will be 10 and 20 ticks from now
    unsigned effort;
    bool is_inside_out, is_getting_back;
    float runs_cost, strokes_cost, rests; // times as much as ever: 1
} Exertion;

float match_length(int games, int sets); // how much the whole match may cost
Tiredness fresh_player(float stamina, float length);
void wear_out(Tiredness *t, const Exertion *e);                                    // every tick of a rally
Tiredness rested(const Tiredness *t, float stamina, Rest rest, const Exertion *e); // for the next point
Tiredness same_again(const Tiredness *t);                                          // after a let or a first fault

float stamina_bar(const Tiredness *t); // how long the bar on the screen is, 0 to 1

#endif
