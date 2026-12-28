#include "table.h"

float line_value(const Line *l, float x)
{
    const Piece *p = l->piece;
    for (int i = 0; i < l->count && l->piece[i].from <= x; ++i) p = &l->piece[i];
    const float length = p->to - p->from;
    return length > 0.0f ? between(p->at_from, p->at_to, within((x - p->from) / length, 0.0f, 1.0f)) : p->at_from;
}

float table_value(const Table *t, float row, float x)
{
    int next = 0;
    while (next < t->count && row >= t->row[next].at) ++next;
    const TableRow *before = &t->row[next ? next - 1 : 0];
    const float a = line_value(&before->line, x);
    if (next == 0 || next == t->count) return a;
    const float b = line_value(&t->row[next].line, x), along = row - before->at, length = t->row[next].at - before->at;
    if (along <= 0.0f) return a;
    return along >= length ? b : between(a, b, along / length);
}
