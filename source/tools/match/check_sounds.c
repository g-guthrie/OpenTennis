// Lets two players play whole games and writes what would be heard: how often each sound comes, and any that the texts do not know.
//   cc -O2 -ffp-contract=off -Igame -o check_sounds tools/match/check_sounds.c game/{player,flight,move,swing,point,play,rules,rules/shots}/*.c game/match/{match,score,sounds}.c -lm
//   ./check_sounds work/match/next 200000 [show]      HUMAN=1: a simple hand plays the near one; FIRST=4: the fifth and the sixth of the roster
#include "match/sounds.h"
#include "play/roster.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct { char name[40]; int times, is_known; } heard[600];
static int heard_count, now, shows;

static int find(const char *name)
{
    for (int i = 0; i < heard_count; ++i) if (!strcmp(heard[i].name, name)) return i;
    snprintf(heard[heard_count].name, sizeof heard->name, "%s", name);
    return heard_count++;
}
static void hears(const char *name, float loud, float side)
{
    ++heard[find(name)].times;
    if (shows) printf("%d %s %.2f %.2f\n", now, name, loud, side);
}
void sound_plays(const char *name, float loud, float side) { hears(name, loud, side); }
void sound_says(const char *name, float after) { hears(name, after, 0); }
void sound_goes_on(const char *name, float loud) { (void)loud; ++heard[find(name)].times; }
void sound_fades(const char *name) { find(name); }

static Text all_of(const char *dir, const char *name)
{
    char path[500];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END);
    const size_t size = (size_t)ftell(f);
    rewind(f);
    char *b = malloc(size);
    if (fread(b, 1, size, f) != size) exit(1);
    fclose(f);
    return (Text){ b, size };
}

static void knows(const char *dir, const char *file) // marks the sounds a text has
{
    const Text t = all_of(dir, file);
    for (const char *at = t.text, *end = at + t.size; at < end; ++at) {
        char name[40];
        if (*at != '#' && sscanf(at, "%39s", name) == 1)
            for (int i = 0; i < heard_count; ++i) if (!strcmp(heard[i].name, name)) heard[i].is_known = 1;
        if (!(at = memchr(at, '\n', (size_t)(end - at)))) break;
    }
}

int main(int argc, char **argv)
{
    static Roster roster;
    static Match m;
    static Sounds sounds;
    char trouble[LONGEST_TROUBLE];
    const char *dir = argv[1];
    const int ticks = atoi(argv[2]);
    shows = argc > 3;
    const Text moves = all_of(dir, "moves.ts4l"), players = all_of(dir, "players.txt");
    const CourtFiles f = { .players = { moves.text, moves.size, all_of(dir, "recordings.ts4r").text },
        .rules = { all_of(dir, "actions.txt"), all_of(dir, "tuning.txt"), all_of(dir, "shots.txt"), all_of(dir, "targets.txt"), all_of(dir, "swings.txt") } };
    if (!read_roster(&roster, players.text, players.size)) return printf("players.txt, line %d\n", roster.bad_line), 1;
    const int first = getenv("FIRST") ? atoi(getenv("FIRST")) : 0;
    const Entrant who[2] = { { roster.name[first], &roster.who[first] }, { roster.name[first + 1], &roster.who[first + 1] } };
    if (!match_open(&m, &f, who, (bool[2]){ getenv("HUMAN") != NULL, false }, 1, trouble)) return printf("%s\n", trouble), 1;
    court_clay(m.court, true);
    sounds_begin(&sounds, &m);
    for (now = 0; now < ticks; ++now) {
        const CourtPad hand = { .flat = now % 50 < 40, .up = now % 300 < 100 ? 1.0f : 0.0f, .risk = true }; // it hits hard and thinks of nothing
        match_tick(&m, (CourtPad[2]){ hand });
        sounds_tick(&sounds, &m, true);
        if (m.score.winner >= 0 && m.phase == MATCH_OVER && m.phase_ticks > 400) { match_again(&m); sounds_begin(&sounds, &m); }
    }
    knows(dir, "sounds/all.txt");
    knows(dir, "sounds/roland-garros.txt");
    int bad = 0;
    for (int i = 0; i < heard_count; ++i) {
        printf("%6d %s%s\n", heard[i].times, heard[i].name, heard[i].is_known ? "" : "   IS NOT KNOWN");
        bad += !heard[i].is_known;
    }
    return bad != 0;
}
