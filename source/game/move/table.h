// A curve as the tuning gives it: straight pieces, one after another.
#ifndef GAME_TABLE_H
#define GAME_TABLE_H

#include "../math/spot.h"

typedef struct Piece {
    float from, to, at_from, at_to;
} Piece;

typedef struct Line {
    const Piece *piece;
    int count;
} Line;

typedef struct TableRow {
    Line line;
    float at;
} TableRow; // the line that holds at this value of the first input

typedef struct Table {
    const TableRow *row;
    int count;
} Table;

float line_value(const Line *l, float x);
float table_value(const Table *t, float row, float x); // between two rows, a mix of both

#endif
