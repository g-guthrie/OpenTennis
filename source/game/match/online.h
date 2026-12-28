// Two people far apart, one match. Each computer plays all of it and is told only the other one's keys: the same keys make the same match.
// Nobody waits for them. What has not arrived yet is guessed to be what he pressed last; when a guess turns out wrong, everything is
// put back to how it was before that tick, and played again with the right keys, all before the next picture.
#ifndef GAME_ONLINE_H
#define GAME_ONLINE_H

#include "../memory_part.h"

#include <stdbool.h>

enum {
    MOST_GUESSED = 10, // ticks: whoever is further ahead of the other one's keys than that has to wait
    MOST_SENT = 32,    // keys in one message
    COMPARED = 60,     // every so many ticks the two make sure that they still play the same match
    MOST_PARTS = 24,
    KEYS_KEPT = 64,
    MOST_TOLD = 32,
    MARKS = 4
};

typedef bool PlayTick(const unsigned keys[2]); // everything that changes in a tick; false: something it needs has not been loaded

typedef struct Online {
    PlayTick *play;
    unsigned (*mark)(void); // of the match as it is
    MemoryPart part[MOST_PARTS];
    int parts;
    size_t size;
    unsigned char *room; // for everything, as it was before each of the last ticks
    int seat;
    int tick;       // the next one to play
    int sent;       // up to here this one's keys are settled: more than `tick` only when it could not play on
    int heard;      // up to here the other one's are known
    int wrong_from; // the first tick that was played with a wrong guess; NONE_WRONG
    unsigned keys[2][KEYS_KEPT];

    struct Told {
        unsigned what;
        int tick;
        bool counts; // it has happened, as far as is known; false: it was in ticks that are played again
    } told[MOST_TOLD];

    int told_last;
    unsigned marks[MARKS];
    int went_back, longest_back; // how often, and how far: for whoever looks after it
} Online;

// parts: all that changes in a tick, and nothing else. false: no room for it
bool online_begin(Online *o, int seat, const MemoryPart *parts, int count, PlayTick *play, unsigned (*mark)(void));
void online_end(Online *o);

// The other one's keys of `count` ticks, from tick `from` on. What is known already is left out.
void online_hears(Online *o, int from, const unsigned *keys, int count);

// Puts right what was guessed wrong, and plays the next tick with these keys. false: it has to wait, and the keys count for nothing.
bool online_goes(Online *o, unsigned mine);

// This one's keys from tick `from` on, for the other one: how many
int online_tells(const Online *o, int from, unsigned out[MOST_SENT]);

// Something that must not happen twice because a tick is played again, as a sound. true: it is new
bool online_is_new(Online *o, const char *what);

// The mark after tick `at`, one of every COMPARED, once both have played it for good. false: not yet, or long ago
bool online_marked(const Online *o, int at, unsigned *mark);

#endif
