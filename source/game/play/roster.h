// The players there are to choose from. They are described in a text file that anybody can read and change (players.txt); its own
// first lines say how.
#ifndef GAME_ROSTER_H
#define GAME_ROSTER_H

#include "player.h"

enum { MOST_PROS = 64, LONGEST_NAME = 24 };

typedef struct Roster {
    int count;
    char name[MOST_PROS][LONGEST_NAME];
    PlayerWho who[MOST_PROS];
    int bad_line; // of the text, when it could not be understood
} Roster;

float roster_skill(const char *what, float rating); // what: "forehand" and so on; from 0 to 100 to what the game goes by, 0 to 1
bool read_roster(Roster *r, const char *text, size_t size);

#endif
