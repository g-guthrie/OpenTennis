// What the rules of the game are read from.
#ifndef GAME_RULE_FILES_H
#define GAME_RULE_FILES_H

#include <stddef.h>

// A whole text, and what is wrong with it, in words.
typedef struct Text {
    const char *text;
    size_t size;
} Text;

enum { LONGEST_TROUBLE = 160 };

typedef struct RuleFiles {
    Text actions, tuning, shots, targets, swings;
} RuleFiles;

#endif
