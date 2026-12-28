// Two computers, one match, and a bad line between them, all in here: do both end up with the very same match, and the one they would have had
// in one room? Two people who press at random; messages that take their time, overtake each other and get lost.
//   clang -O2 -ffp-contract=off -Igame -o check_online tools/match/check_online.c <the game's files>; ./check_online PACKS [TICKS SLOW LOST SEED]
//   SLOW: ticks a message takes at least; as many again by chance. LOST: of a hundred.
#include "match/match.h"
#include "match/online.h"
#include "play/roster.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void *all_of(const char *dir, const char *name, size_t *size)
{
    char path[500];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "rb");
    if (!f) exit((perror(path), 1));
    fseek(f, 0, SEEK_END);
    *size = (size_t)ftell(f);
    rewind(f);
    void *b = malloc(*size);
    if (fread(b, 1, *size, f) != *size) exit(1);
    fclose(f);
    return b;
}

static unsigned dice = 1;

static int chance(int of)
{
    dice = dice * 1664525u + 1013904223u;
    return (int)((dice >> 8) % (unsigned)of);
}

static CourtPad pad_of(unsigned k)
{
    return (CourtPad){ (float)(k & 1) - (float)(k >> 1 & 1), (float)(k >> 2 & 1) - (float)(k >> 3 & 1), k >> 4 & 1, k >> 5 & 1,
        k >> 6 & 1, k >> 7 & 1, k >> 8 & 1, k >> 9 & 1, k >> 10 & 1 };
}

static Match matches[3];
static Online online[2];
static int not_there[2]; // ticks for which a file seems to be missing
static double worst;

static bool play(int i, const unsigned keys[2])
{
    if (not_there[i] > 0) return --not_there[i], false;
    match_tick(&matches[i], (CourtPad[2]){ pad_of(keys[0]), pad_of(keys[1]) });
    return true;
}

static bool play_0(const unsigned keys[2]) { return play(0, keys); }

static bool play_1(const unsigned keys[2]) { return play(1, keys); }

static unsigned mark_0(void) { return match_mark(&matches[0]); }

static unsigned mark_1(void) { return match_mark(&matches[1]); }

static unsigned presses(unsigned now) // one key more or less, now and then
{
    static const unsigned MOSTLY[] = { 1, 2, 4, 8, 16, 32, 64, 1, 2, 32, 16, 128, 256, 512 };
    return chance(9) ? now : chance(3) ? now & ~MOSTLY[chance(14)] : now ^ MOSTLY[chance(14)];
}

typedef struct Message {
    int arrives, from, count;
    unsigned keys[MOST_SENT];
} Message;

int main(int argc, char **argv)
{
    enum { ON_THEIR_WAY = 256 };

    const char *dir = argv[1];
    const int ticks = argc > 2 ? atoi(argv[2]) : 6000, slow = argc > 3 ? atoi(argv[3]) : 3, lost = argc > 4 ? atoi(argv[4]) : 5;
    dice = argc > 5 ? (unsigned)atoi(argv[5]) : 1;
    size_t z;
    CourtFiles f = { .players = { .recordings = all_of(dir, "recordings.ts4r", &z) } };
    f.players.moves = all_of(dir, "moves.ts4l", &f.players.moves_size);
    RuleFiles *r = &f.rules;
    r->actions.text = all_of(dir, "actions.txt", &r->actions.size);
    r->tuning.text = all_of(dir, "tuning.txt", &r->tuning.size);
    r->shots.text = all_of(dir, "shots.txt", &r->shots.size);
    r->targets.text = all_of(dir, "targets.txt", &r->targets.size);
    r->swings.text = all_of(dir, "swings.txt", &r->swings.size);
    static Roster roster;
    if (!read_roster(&roster, all_of(dir, "players.txt", &z), z)) return 1;
    const Entrant who[2] = { { roster.name[0], &roster.who[0] }, { roster.name[1], &roster.who[1] } };
    char trouble[LONGEST_TROUBLE];
    for (int i = 0; i < 3; ++i) {
        if (!match_open(&matches[i], &f, who, (bool[2]){ true, true }, 77, trouble)) return puts(trouble), 1;
        if (getenv("NEW")) {
            Lab lab = lab_usual();
            lab.is_on = true;
            court_plays(matches[i].court, &lab);
        }
        for (int k = 0; k < 2; ++k) court_assists(matches[i].court, k, true);
    }
    for (int i = 0; i < 2; ++i) {
        MemoryPart parts[MOST_PARTS];
        if (!online_begin(&online[i], i, parts, match_parts(&matches[i], parts), i ? play_1 : play_0, i ? mark_1 : mark_0))
            return 1;
    }
    static Message way[2][ON_THEIR_WAY]; // to each
    static unsigned pressed[2][1 << 20];
    int sent = 0, waited[2] = { 0 }, known[2] = { 0 }, compared[2] = { 0 };
    unsigned now[2] = { 0 };
    static unsigned marks[2][1 << 14];
    for (int t = 0; compared[0] < ticks || compared[1] < ticks; ++t) {
        if (t > 20 * ticks) return puts("they wait for each other for ever"), 1;
        for (int i = 0; i < 2; ++i) {
            for (int k = 0; k < ON_THEIR_WAY; ++k)
                if (way[i][k].count && way[i][k].arrives <= t) {
                    online_hears(&online[i], way[i][k].from, way[i][k].keys, way[i][k].count);
                    way[i][k].count = 0;
                }
            known[!i] =
                online[i].heard; // the other one is told this with every message; here he simply knows it a little too early
            if (!chance(700)) not_there[i] = chance(12);
            if (i == 1 && !chance(40)) continue; // his clock is a little slow
            const int before = online[i].sent;
            now[i] = presses(now[i]);
            struct timespec begun, over;
            clock_gettime(CLOCK_MONOTONIC, &begun);
            if (!online_goes(&online[i], now[i])) ++waited[i];
            clock_gettime(CLOCK_MONOTONIC, &over);
            const double took = 1e3 * (double)(over.tv_sec - begun.tv_sec) + 1e-6 * (double)(over.tv_nsec - begun.tv_nsec);
            if (took > worst) worst = took;
            if (online[i].sent > before) pressed[i][before] = now[i];
            unsigned mark;
            while (compared[i] < online[i].tick && online_marked(&online[i], compared[i], &mark)) {
                marks[i][compared[i] / COMPARED] = mark;
                compared[i] += COMPARED;
            }
            Message *m = &way[!i][sent++ % ON_THEIR_WAY];
            *m = (Message){ .arrives = t + slow + chance(slow + 1), .from = known[i] };
            m->count = online_tells(&online[i], m->from, m->keys);
            if (chance(100) < lost) m->count = 0;
        }
    }
    int bad = 0, points = 0;
    for (int t = 0; t < ticks; ++t) { // the same in one room
        const MatchPhase was = matches[2].phase;
        match_tick(&matches[2], (CourtPad[2]){ pad_of(pressed[0][t]), pad_of(pressed[1][t]) });
        points += matches[2].phase == MATCH_OVER && was != MATCH_OVER;
        if (t % COMPARED) continue;
        for (int i = 0; i < 2; ++i)
            if (t < compared[i] && marks[i][t / COMPARED] != match_mark(&matches[2])) {
                if (!bad++) printf("computer %d is wrong from tick %d on\n", i + 1, t);
            }
    }
    printf("%d ticks, %d points; compared up to %d and %d; put right %d and %d times, by up to %d ticks; waited %d and %d; "
           "longest tick %.1f ms, %.2f MB: %s\n",
        ticks, points, compared[0], compared[1], online[0].went_back, online[1].went_back,
        online[0].longest_back > online[1].longest_back ? online[0].longest_back : online[1].longest_back, waited[0], waited[1],
        worst, 1e-6 * (double)online[0].size, bad ? "NOT the same" : "the same match");
    return bad != 0;
}
