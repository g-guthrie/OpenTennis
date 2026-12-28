#include "text.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char BETWEEN_WORDS[] = " \t\r,:";

const char *next_line(Words *w, const char *at, const char *end)
{
    const char *stop = memchr(at, '\n', (size_t)(end - at));
    if (!stop) stop = end;
    const char *comment = memchr(at, '#', (size_t)(stop - at));
    const size_t length = (size_t)((comment ? comment : stop) - at);
    if (length >= LONGEST_LINE) return NULL;
    memcpy(w->text, at, length);
    w->text[length] = 0;
    w->count = 0;
    for (char *word = strtok(w->text, BETWEEN_WORDS); word; word = strtok(NULL, BETWEEN_WORDS)) {
        if (w->count == MOST_WORDS) return NULL;
        w->word[w->count++] = word;
    }
    return stop < end ? stop + 1 : end;
}

bool read_number(const char *word, float least, float most, float *number)
{
    char *end;
    *number = strtof(word, &end);
    return end != word && !*end && *number >= least && *number <= most;
}

// ---- what is said about a thing ----

enum { MOST_ROWS = 32 };

bool read_reals(const Said *s, int count, float *to)
{
    if (s->count != count) return false;
    for (int i = 0; i < count; ++i)
        if (!read_number(s->word[i], -1e6f, 1e6f, &to[i])) return false;
    return true;
}

bool read_ticks(const Said *s, int count, int *to)
{
    float number;
    if (s->count != count) return false;
    for (int i = 0; i < count; ++i) {
        if (!read_number(s->word[i], -1e6f, 1e6f, &number) || number != floorf(number)) return false;
        to[i] = (int)number;
    }
    return true;
}

bool read_flag(const Said *s, bool *to)
{
    if (s->count != 1) return false;
    *to = !strcmp(s->word[0], "yes");
    return *to || !strcmp(s->word[0], "no");
}

bool read_curve(Memory *memory, const Said *s, Line *to)
{
    if (s->count < 4 || s->count % 2) return false;
    Piece *piece = keep(memory, (size_t)s->count / 2 - 1, sizeof *piece);
    float x, y, next_x, next_y;
    int count = 0;
    if (!piece || !read_number(s->word[0], -1e6f, 1e6f, &x) || !read_number(s->word[1], -1e6f, 1e6f, &y)) return false;
    for (int i = 2; i < s->count; i += 2, x = next_x, y = next_y) {
        if (!read_number(s->word[i], x, 1e6f, &next_x) || !read_number(s->word[i + 1], -1e6f, 1e6f, &next_y)) return false;
        // Two points above each other are a jump and need no piece; but if the curve begins so, the first says what holds before it.
        if (next_x > x || !count) piece[count++] = (Piece){ x, next_x, y, next_y };
    }
    *to = (Line){ piece, count };
    return count > 0;
}

// Takes "at VALUE" away from the front.
bool read_at(Said *s, float least, float most, float *at)
{
    if (s->count < 2 || strcmp(s->word[0], "at") || !read_number(s->word[1], least, most, at)) return false;
    s->word += 2;
    s->count -= 2;
    return true;
}

bool read_surface(Memory *memory, Said *s, Table *to)
{
    TableRow *row = to->row ? (TableRow *)to->row : keep(memory, MOST_ROWS, sizeof *row);
    if (!row || to->count == MOST_ROWS || !read_at(s, -1e6f, 1e6f, &row[to->count].at)) return false;
    if (to->count && row[to->count].at <= row[to->count - 1].at) return false;
    if (!read_curve(memory, s, &row[to->count].line)) return false;
    *to = (Table){ row, to->count + 1 };
    return true;
}

// ---- going through a file ----

Reading begin_reading(const char *name, Text file, char *trouble)
{
    return (Reading){ .file = name, .at = file.text, .end = file.text + file.size, .trouble = trouble };
}

Next next_said(Reading *r) // the next line that says something
{
    do {
        if (r->at >= r->end) return NEXT_END;
        ++r->line;
        if (!(r->at = next_line(&r->w, r->at, r->end))) {
            snprintf(r->trouble, LONGEST_TROUBLE, "%s, line %d is too long", r->file, r->line);
            return NEXT_BAD;
        }
    } while (!r->w.count);
    return NEXT_LINE;
}

bool wrong(const Reading *r, const char *what)
{
    snprintf(r->trouble, LONGEST_TROUBLE, "%s, line %d: %.40s %s", r->file, r->line, r->w.word[0], what);
    return false;
}

bool lacks(const Reading *r, const char *who, const char *what)
{
    snprintf(r->trouble, LONGEST_TROUBLE, "%s: %.40s %s", r->file, who, what);
    return false;
}

int find_word(const char *const *list, int count, const char *word) // -1: it is not there
{
    for (int i = 0; i < count; ++i)
        if (!strcmp(list[i], word)) return i;
    return -1;
}
