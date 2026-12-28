// What is to be heard of a match: rackets, ball, feet, voices, the crowd and the umpire. It listens to the match from outside, and
// nothing in the game goes by it. The sounds have names; which clips they are says sounds/*.txt.
#ifndef GAME_SOUNDS_H
#define GAME_SOUNDS_H

#include "match.h"

typedef struct Foot {
    Spot at;
    float fastest; // since it last stood, cm a second
} Foot;

typedef struct Sounds {
    CourtView before; // as the last tick was
    Score score;
    MatchPhase phase;
    int hits;         // of this point
    float excitement; // of the crowd, 0 to 1
    bool on_cord_told;
    Spot ball_way; // of the last tick, cm
    Foot foot[2][2];
    bool has_feet;
    unsigned dice;
} Sounds;

void sounds_begin(Sounds *s, const Match *m);
void sounds_tick(Sounds *s, const Match *m, bool is_clay); // after match_tick

// ---- what the platform has to do for it ----

// loud: 0 to 1; side: -1 left, 1 right.
void sound_plays(const char *name, float loud, float side);
void sound_goes_on(const char *name, float loud); // a loop, from now on so loud; softly
void sound_fades(const char *name);
// The umpire: once he is done with what came before; after: seconds from now at least
void sound_says(const char *name, float after);

#endif
