// The numbers of movement, waiting, swings and serves (tuning.txt). The file says what each one is.
#ifndef GAME_TUNING_H
#define GAME_TUNING_H

#include "text.h"

struct Rules;
bool read_tuning(struct Rules *k, Text file, char trouble[LONGEST_TROUBLE]);

#endif
