// The shots: how the ball of each flies (shots.txt), where it is aimed (targets.txt), and which swings may be played for it (swings.txt).
#ifndef GAME_SHOTS_FILE_H
#define GAME_SHOTS_FILE_H

#include "text.h"

struct Rules;
bool read_targets(struct Rules *k, Text file, char trouble[LONGEST_TROUBLE]);
bool read_shots(struct Rules *k, Text file, char trouble[LONGEST_TROUBLE]); // after the targets, which it names
bool read_swings(struct Rules *k, Text file, char trouble[LONGEST_TROUBLE]);

#endif
