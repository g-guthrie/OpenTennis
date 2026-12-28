// The 37 shots, and which of them a player plays.
#ifndef GAME_SHOTS_H
#define GAME_SHOTS_H

#include <stdbool.h>

typedef enum ShotName {
    SHOT_TOPSPIN_FINESSE,
    SHOT_SLICE_FINESSE,
    SHOT_FLAT_FINESSE,
    SHOT_LOB_FINESSE,
    SHOT_TOPSPIN_MEDIUM,
    SHOT_SLICE_MEDIUM,
    SHOT_FLAT_MEDIUM,
    SHOT_LOB_MEDIUM,
    SHOT_TOPSPIN_POWERFUL,
    SHOT_SLICE_POWERFUL,
    SHOT_FLAT_POWERFUL,
    SHOT_LOB_POWERFUL,
    SHOT_TOPSPIN_RISKY,
    SHOT_SLICE_RISKY,
    SHOT_FLAT_RISKY,
    SHOT_LOB_RISKY, // nobody ever plays these four
    SHOT_TOPSPIN_VOLLEY,
    SHOT_SLICE_VOLLEY,
    SHOT_DROP_VOLLEY,
    SHOT_FLAT_VOLLEY,
    SHOT_SERVE_TOPSPIN_MEDIUM,
    SHOT_SERVE_TOPSPIN_POWERFUL,
    SHOT_SERVE_TOPSPIN_FINESSE,
    SHOT_SERVE_SLICE_MEDIUM,
    SHOT_SERVE_SLICE_POWERFUL,
    SHOT_SERVE_SLICE_FINESSE,
    SHOT_SERVE_FLAT_MEDIUM,
    SHOT_SERVE_FLAT_POWERFUL,
    SHOT_SERVE_FLAT_FINESSE,
    SHOT_STICK_SERVE_TOPSPIN,
    SHOT_STICK_SERVE_SLICE,
    SHOT_STICK_SERVE_FLAT,
    SHOT_DROP,
    SHOT_SMASH,
    SHOT_DEFENSIVE, // nor the defensive one
    SHOT_OFF_FRAME,
    SHOT_OFF_FRAME_DOWN,
    SHOTS
} ShotName;

extern const char *const SHOT_SPELLED[SHOTS]; // as shots.txt has them

typedef struct ShotWanted {
    bool topspin, slice, lob, medium, powerful, risk, smash; // what is asked for
    bool from_ground, serves_by_button, serves_by_stick;     // from_ground: not a volley
    bool is_mistimed, is_too_close;                          // the ball comes off the frame
} ShotWanted;

ShotName which_shot(const ShotWanted *w);

#endif
