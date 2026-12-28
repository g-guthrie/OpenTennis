// A player's body as the match needs it: everything in this folder, asked in plain numbers. Nothing here decides anything
// about tennis.
//
//     LiveStage *stage = live_stage_open(files, seed);
//     Live *p = live_open(stage, who);
//     live_restart(p, -1300.0f, 0.0f, tick);
//     live_knows(p, &what);
//     go_over(live_choosing(p), request, choice, asked);
//     live_play(p);                                      60 times a second
//     live_bones(p, bones);
//
// Places are the player's own: cm, x is negative on their half and grows towards the net, z grows to their left. Headings are
// radians from there, positive to the right. A left-hander is a right-hander in a mirror; that is taken care of here.
#ifndef GAME_LIVE_H
#define GAME_LIVE_H

#include <stddef.h>

#include "../memory_part.h"
#include "bones.h"
#include "plan.h"
#include "plant.h"
#include "correct.h"

typedef struct LiveStage LiveStage; // what both players share
typedef struct Live Live;

// moves.ts4l (library.h) and recordings.ts4r (shelf.h).
typedef struct LiveFiles {
    const void *moves;
    size_t moves_size;
    const void *recordings;
} LiveFiles;

LiveStage *live_stage_open(LiveFiles files, unsigned seed); // NULL: a file is damaged, or there is no memory
void live_stage_close(LiveStage *s);
void live_stage_filled(LiveStage *s, size_t size); // so much of the recordings has arrived; 0: all
void live_point_begins(LiveStage *s);              // a reaction shown rests for some points

typedef struct LiveWho {
    bool is_left, is_woman;
    int height; // cm
} LiveWho;

Live *live_open(LiveStage *s, LiveWho who);
void live_close(Live *p);
void live_restart(Live *p, float x, float z, int tick); // as if nothing had been before; no clip plays

// ---- what the lists of clips and the swings go by ----

void live_knows(Live *p, const Facts *facts, const SwingWish *swing);
void live_pace(Live *p, Pace pace);
// soon: some reactions do not go with it
void live_will_stand(Live *p, const bool wide[2], bool far_back, bool at_net, bool not_at_net);
void live_twists(Live *p, float much); // how much of a run the back takes up, 0 to 1

Choosing *live_choosing(Live *p); // clips are asked for with it (play/acts.h)
Following *live_looks(Live *p);

// ---- a tick ----

void live_expects(Live *p, bool is_held, Spot ball, int tick); // where and when he is to meet the ball
void live_may_frame(Live *p, bool may);                        // a poor swing may meet the ball with the frame
void live_bends_way(Live *p);   // to the ball or the step that the newest clip is for; with the pace of the tick before
bool live_was_lowered(Live *p); // the ball was too high for the swing that was bent to it: it is met lower, and comes off the
                                // frame unless the timing is right
void live_play(Live *p);
void live_put(Live *p, float x, float z);

// ---- how he stands ----

const Bone *live_bones(const Live *p, int *count); // seen from his place; until the next tick
Spot live_place(const Live *p);
Spot live_racket(const Live *p); // the middle of the strings
int live_build(const Live *p);   // which of the builds for his height, from the smallest

enum { MOST_WAY_AHEAD = 64 }; // ticks

int live_ahead(const Live *p, Spot steps[MOST_WAY_AHEAD]); // how far from here after each of the next ticks

// ---- what plays ----

typedef struct LiveClip {
    int number; // -1: none
    bool is_swing;
} LiveClip;

LiveClip live_shows(const Live *p);
bool live_passed(const Live *p, unsigned cue); // the clip that shows came past this mark of it in the last tick
Spot live_foot(const Live *p, bool is_second); // from the player's place
unsigned live_plays(const Live *p);            // the name of the clip
unsigned live_plays_of(const Live *p);         // the name of the set it belongs to; 0: of none

typedef enum TagSort { SORT_POWER_GRADE = 7, SORT_AIM_GRADE = 8, SORT_EFFORT = 23 } TagSort; // of the words a clip is marked with

unsigned live_effort(const Live *p, int clip);
bool live_has_tag(const Live *p, unsigned group, unsigned tag);
float live_busy(const Live *p);          // frames until the newest swing may be left; 0: there is none
int live_frames_to_leave(const Live *p); // the same of the newest clip with two doors, once it plays; -1: none
int live_to_last_door(const Live *p);

// ---- a swing at the ball ----

typedef struct LivePiece {
    int first, last;
} LivePiece; // of the way: on it the ball only rises, or only falls; last is in it

typedef struct LiveBall {
    const Instant *way; // by ticks of the match
    const LivePiece *pieces;
    int count, bounces[2];
    bool is_far, falls_first;
} LiveBall;

void live_new_ball(Live *p, const LiveBall *ball);
void live_no_ball(Live *p);
void live_wishes(Live *p); // looks up which swings are wanted, so that it need not be done when one is planned
int live_tries(Live *p, bool latest, int within, bool only_looks); // ticks until a swing can start, 0: it does, -1: none
void live_spends_swing(Live *p);                                   // the one decided on has met its ball

// Of the swing decided on: the tick it meets the ball, the first name it has of a sort, the degrees between which the ball
// can leave it.
int live_contact(const Live *p);
unsigned live_swing_word(const Live *p, TagSort sort);
void live_racket_fan(const Live *p, float *from, float *to);

// ---- a last step, and a swing at nothing ----

// Finds the step, and keeps it for when it is asked for. until: the tick it is done.
bool live_plants(Live *p, bool is_miss, const PlantWish *w, int *until);

// ---- the serve ----

void live_give_ball(Live *p);
void live_struck(Live *p); // the ball has been hit

typedef struct LiveToss {
    Spot ball, contact;
} LiveToss;

LiveToss live_toss(const Live *p);
unsigned live_serve_clip(const Live *p);
void live_ticks_to(const Live *p, int to[8]); // of the ball in the hand

// What changes in it while a match is played: into `out`; returned: how many (memory_part.h)
int live_parts(Live *p, MemoryPart *out);
int live_stage_parts(LiveStage *s, MemoryPart *out);

#endif
