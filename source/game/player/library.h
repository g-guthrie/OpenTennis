// Everything the animation is chosen, planned and reached by: the clips and the kinds they come in, the rules of what goes over
// into what, and the room each swing can reach. It lies in one file (moves.ts4l).
#ifndef GAME_LIBRARY_H
#define GAME_LIBRARY_H

#include <stddef.h>

#include "ahead.h"
#include "build.h"
#include "correct.h"
#include "plan.h"
#include "plant.h"
#include "reach.h"
#include "toss.h"

// Which pieces of the packed recordings one is made of: two, where it was cut (split above 0).
typedef struct PieceOf {
    int file, number;
} PieceOf;

typedef struct RecordingPieces {
    PieceOf first, rest;
    float split;
} RecordingPieces;

// What is done to every body. The bones by the sums of their names.
typedef struct BodyRules {
    Follow head;
    uint32_t hips, head_bone, neck, feet[2];
    float ground, most_lift;
} BodyRules;

// A Figure whose bones are still sums of names.
typedef struct NamedScale {
    uint32_t bone;
    float by;
    int with_next;
} NamedScale;

typedef struct NamedFigure {
    const NamedScale *scale;
    int count, height, tallest;
    float size;
} NamedFigure;

typedef struct Tables {
    Library lib;
    const Clip *clips; // the same ones, in a row

    const Recording *recordings;
    const RecordingPieces *pieces;
    int recording_count;
    const PathPoint *path;
    int path_count;
    const Spot *spots;
    int spot_count; // where swings and bounces meet the ball

    const ReachInfo *infos;
    const ReachRoom *rooms;
    int info_count;
    const Spot *room_spots; // of all rooms
    int room_spot_count;

    // The swings are the clips from the first one on, men's and women's.
    int swing_count;
    const SwingRoom *swings;
    const Leg *legs;
    int leg_count; // of all swings, one after the other
    const uint8_t *first_legs;
    int first_leg_count;
    SwingTree tree;
    int node_count;

    const TagGroup *tags;
    int tag_groups, tag_words; // of each clip

    // rules
    float tempo;
    ChangeRules change;
    TossRules toss;
    bool to_contact, own_clock;
    StepList last_steps, misses; // what may follow a run: to stand and hit, or to swing at nothing
    BodyRules body;
    bool jumps_always;
    const NamedFigure *figures[2]; // a man's, a woman's; see figures_of
    int figure_count[2];

    void *kept;
} Tables;

bool tables_open(Tables *t, const void *file, size_t size); // false: it is damaged
void tables_close(Tables *t);

// The same file is written and read by one and the same description of what is in it.
typedef struct MovesFile {
    Tables *t;
    const unsigned char *at, *end;
    bool (*writes)(const void *bytes, size_t size); // NULL: it is read
    bool is_bad;
} MovesFile;

// The proportions of men or of women; `names` are the bones' (name_sum). Returns how many figures.
enum { MOST_FIGURES = 8 };

int figures_of(const Tables *t, int setup, const char *const *names, int bones, Figure out[MOST_FIGURES],
    BoneScale scales[MOST_FIGURES][MOST_SCALES]);

#endif
