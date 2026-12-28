#include "online.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "../player/bones.h"

enum {
    NONE_WRONG = INT_MAX,
    ROOMS = MOST_GUESSED + 2,
    SAME_EVENT = 9 // ticks by which one may move when it is played again
};

static unsigned *key(Online *o, int who, int tick) { return &o->keys[who][tick % KEYS_KEPT]; }

static int sooner(int a, int b) { return a < b ? a : b; }

// ---- as it was ----

static unsigned char *room_of(const Online *o, int tick) { return o->room + (size_t)(tick % ROOMS) * o->size; }

static void keeps(const Online *o)
{
    unsigned char *to = room_of(o, o->tick);
    for (int i = 0; i < o->parts; to += o->part[i++].size) memcpy(to, o->part[i].at, o->part[i].size);
}

static void goes_back(const Online *o, int tick)
{
    const unsigned char *from = room_of(o, tick);
    for (int i = 0; i < o->parts; from += o->part[i++].size) memcpy(o->part[i].at, from, o->part[i].size);
}

// ---- a tick ----

static bool plays(Online *o)
{
    const int other = !o->seat;
    if (o->tick >= o->heard) *key(o, other, o->tick) = o->heard ? *key(o, other, o->heard - 1) : 0;
    keeps(o);
    if (!o->play((unsigned[2]){ *key(o, 0, o->tick), *key(o, 1, o->tick) })) {
        goes_back(o, o->tick);
        return false;
    }
    if (o->tick % COMPARED == 0) o->marks[o->tick / COMPARED % MARKS] = o->mark();
    ++o->tick;
    return true;
}

static void puts_right(Online *o)
{
    const int from = o->wrong_from, back = o->tick - from;
    o->wrong_from = NONE_WRONG;
    if (back <= 0) return;
    ++o->went_back;
    if (back > o->longest_back) o->longest_back = back;
    goes_back(o, from);
    o->tick = from;
    for (int i = 0; i < MOST_TOLD; ++i)
        if (o->told[i].tick >= from) o->told[i].counts = false;
}

bool online_goes(Online *o, unsigned mine)
{
    puts_right(o);
    while (o->tick < o->sent)
        if (!plays(o)) return false;
    if (o->sent - o->heard >= MOST_GUESSED) return false;
    *key(o, o->seat, o->sent++) = mine;
    return plays(o);
}

// ---- the other one ----

void online_hears(Online *o, int from, const unsigned *keys, int count)
{
    if (from < 0 || from > o->heard || count > MOST_SENT) return;
    for (int i = o->heard - from; i < count; ++i, ++o->heard) {
        unsigned *k = key(o, !o->seat, o->heard);
        if (o->heard < o->tick && *k != keys[i]) o->wrong_from = sooner(o->wrong_from, o->heard);
        *k = keys[i];
    }
}

int online_tells(const Online *o, int from, unsigned out[MOST_SENT])
{
    if (from < 0 || o->sent - from >= KEYS_KEPT) return 0;
    int count = 0;
    while (from + count < o->sent && count < MOST_SENT) {
        out[count] = o->keys[o->seat][(from + count) % KEYS_KEPT];
        ++count;
    }
    return count;
}

bool online_marked(const Online *o, int at, unsigned *mark)
{
    const bool is_settled = at < o->heard && at < o->tick && at < o->wrong_from;
    if (!is_settled || at + COMPARED * MARKS <= o->tick) return false;
    *mark = o->marks[at / COMPARED % MARKS];
    return true;
}

// ---- what happens once ----

bool online_is_new(Online *o, const char *what)
{
    const unsigned name = name_sum(what);
    for (int i = 0; i < MOST_TOLD; ++i) {
        struct Told *t = &o->told[i];
        if (t->counts || t->what != name || abs(t->tick - o->tick) > SAME_EVENT) continue;
        t->tick = o->tick;
        t->counts = true;
        return false;
    }
    o->told_last = (o->told_last + 1) % MOST_TOLD;
    o->told[o->told_last] = (struct Told){ name, o->tick, true };
    return true;
}

// ---- there and away ----

bool online_begin(Online *o, int seat, const MemoryPart *parts, int count, PlayTick *play, unsigned (*mark)(void))
{
    online_end(o);
    if (count > MOST_PARTS) return false;
    *o = (Online){ .play = play, .mark = mark, .parts = count, .seat = seat, .wrong_from = NONE_WRONG };
    memcpy(o->part, parts, (size_t)count * sizeof *parts);
    for (int i = 0; i < count; ++i) o->size += parts[i].size;
    for (int i = 0; i < MOST_TOLD; ++i) o->told[i] = (struct Told){ .tick = -KEYS_KEPT, .counts = true };
    return (o->room = malloc(ROOMS * o->size)) != NULL;
}

void online_end(Online *o)
{
    free(o->room);
    *o = (Online){ 0 };
}
