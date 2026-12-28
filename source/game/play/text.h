// Text files that people read and change: one thing a line, first its name, then what is said about it. What follows a # is for people.
#ifndef GAME_TEXT_H
#define GAME_TEXT_H

#include "rule_files.h"
#include "../move/table.h"
#include "memory.h"

#include <stdbool.h>

enum { MOST_WORDS = 64, LONGEST_LINE = 1000 };

typedef struct Words {
    char text[LONGEST_LINE];
    char *word[MOST_WORDS];
    int count;
} Words;

// Takes one line apart; commas and colons only part the words. Where the next line begins; NULL: this one is too long.
const char *next_line(Words *w, const char *at, const char *end);
bool read_number(const char *word, float least, float most, float *number); // false: not a number, or not between the two

// What is said about a thing: the words after its name. All of these are false when it cannot be that. Curves need memory.
typedef struct Said {
    char **word;
    int count;
} Said;

bool read_reals(const Said *s, int count, float *to);
bool read_ticks(const Said *s, int count, int *to);
bool read_flag(const Said *s, bool *to);                   // yes or no
bool read_curve(Memory *memory, const Said *s, Line *to);  // x y, x y ...
bool read_at(Said *s, float least, float most, float *at); // takes "at VALUE" away from the front
bool read_surface(Memory *memory, Said *s, Table *to);     // at VALUE: x y, x y ... one more row each time

// ---- going through a file, line by line; what is wrong with it goes to `trouble` ----

typedef struct Reading {
    const char *file, *at, *end;
    int line;
    Words w;
    char *trouble;
} Reading;

typedef enum Next { NEXT_LINE, NEXT_END, NEXT_BAD } Next;

Reading begin_reading(const char *name, Text file, char *trouble);
Next next_said(Reading *r);                                          // the next line that says something
bool wrong(const Reading *r, const char *what);                      // false, always: this line cannot be
bool lacks(const Reading *r, const char *who, const char *what);     // false, always
int find_word(const char *const *list, int count, const char *word); // -1: it is not there

#endif
