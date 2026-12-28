// Which recordings of movements a match uses, and how often: tools/match/order.py lays them out in that order, so that a match can begin early.
//   sh tools/match/often.sh       writes a line per recording that was used: where its data lie in the file, and in how many points it was seen
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "match/match.h"
#include "play/roster.h"
#include "player/recording.h"

void mixes(const Mixed *m, int count,
    Bones *b); // the game's own mix_recordings: often.sh gives it this name, so that it is counted here first

static const unsigned char *file;
static int point = 1, seen_in[1 << 24], points_with[1 << 24]; // by where the data lie, in fours

void mix_recordings(const Mixed *m, int count, Bones *b)
{
    for (int i = 0; i < count; ++i) {
        const size_t at = (size_t)(m[i].r->data - file) / 4;
        if (m[i].weight < 0x1p-23f || seen_in[at] == point) continue;
        seen_in[at] = point;
        ++points_with[at];
    }
    mixes(m, count, b);
}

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

int main(int argc, char **argv) // PACKS POINTS FIRST-PRO CLAY HUMAN NEW; FIRST-PRO -1: always the two that a match begins with
{
    const char *dir = argv[1];
    const int points = atoi(argv[2]), clay = atoi(argv[4]), human = atoi(argv[5]);
    int next = atoi(argv[3]);
    size_t size, z;
    CourtFiles f = { .players = { .recordings = file = all_of(dir, "recordings.ts4r", &size) } };
    f.players.moves = all_of(dir, "moves.ts4l", &f.players.moves_size);
    RuleFiles *r = &f.rules;
    r->actions.text = all_of(dir, "actions.txt", &r->actions.size);
    r->tuning.text = all_of(dir, "tuning.txt", &r->tuning.size);
    r->shots.text = all_of(dir, "shots.txt", &r->shots.size);
    r->targets.text = all_of(dir, "targets.txt", &r->targets.size);
    r->swings.text = all_of(dir, "swings.txt", &r->swings.size);
    static Roster roster;
    if (!read_roster(&roster, all_of(dir, "players.txt", &z), z)) return 1;
    char trouble[LONGEST_TROUBLE];
    unsigned dice = 7u * (unsigned)next + 1u;
    while (point <= points) {
        Match m;
        const bool are_usual = atoi(argv[3]) < 0;
        const int a = are_usual ? 0 : next % roster.count, b = are_usual ? 1 : (next + 1 + next / roster.count) % roster.count;
        const Entrant who[2] = { { roster.name[a], &roster.who[a] }, { roster.name[b], &roster.who[b] } };
        ++next;
        if (!match_open(&m, &f, who, (bool[2]){ human, false }, dice, trouble)) return 1;
        court_clay(m.court, clay);
        if (atoi(argv[6])) {
            Lab lab = lab_usual();
            lab.is_on = true;
            court_plays(m.court, &lab);
        }
        CourtPad pads[2] = { { 0 } };
        for (int n = 0, t = 0; n < 30 && point <= points; ++t) { // a hand that does this and that
            dice = dice * 1664525u + 1013904223u;
            const unsigned d = dice >> 8;
            if (human && d % 12 == 0) {
                pads[0] = (CourtPad){
                    .right = (float)((int)(d / 12 % 3) - 1), .up = (float)((int)(d / 36 % 3) - 1), .to_net = d / 108 % 9 == 0
                };
                (bool *[]){ &pads[0].flat, &pads[0].topspin, &pads[0].slice, &pads[0].lob,
                    &pads[0].drop }[d / 972 % 5][0] = d / 4860 % 3 != 0;
            }
            const MatchPhase was = m.phase;
            match_tick(&m, pads);
            if (was == MATCH_OVER && m.phase != MATCH_OVER) {
                ++n;
                ++point;
            }
        }
        match_close(&m);
    }
    for (size_t i = 0; i < size / 4; ++i)
        if (points_with[i]) printf("%zu %d\n", 4 * i, points_with[i]);
    return 0;
}
