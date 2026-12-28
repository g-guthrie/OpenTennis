// Plays the scenes of the screen: a tree of nodes, clips that move them, and scripts that say which clip comes after which.
// Lengths are the screen's: 480 high, the middle is 0, y up.
#ifndef GAME_SCENE_H
#define GAME_SCENE_H

#include "../memory_part.h"

#include <stdbool.h>

typedef struct Scene Scene;

typedef struct ScreenPoint {
    float x, y, u, v, color[4];
} ScreenPoint; // three make a triangle

Scene *scene_open(const void *file, size_t size);                 // the file has to stay
const unsigned char *scene_picture(const Scene *s, size_t *size); // a png

// A part is a piece of the scenes with clips of its own: "Score", "Icon1", "Player2"... Its script is a line of steps, one after the other.
// "Player2+" is a second script for the same part, that runs beside the first.
typedef enum Step {
    STEP_PLAY,  // and wait for its end
    STEP_BACK,  // the same, backwards
    STEP_LOOP,  // from now on
    STEP_END,   // at once as it is at its end
    STEP_START, // at once as it is at its start
    STEP_WAIT
} Step;

void scene_script(Scene *s, const char *part); // forget what was still to come
void scene_stop(Scene *s, const char *part);   // what loops in it
void scene_step(Scene *s, const char *part, Step step, const char *clip);
void scene_frame(Scene *s, const char *part, const char *clip, int frame); // at once as it is after so many frames
void scene_wait(Scene *s, const char *part, float seconds);

void scene_text(Scene *s, const char *part, const char *node, const char *text);
void scene_put(Scene *s, const char *root, float x, float y);
void scene_fade(Scene *s, const char *root, float alpha);
void scene_leave_out(Scene *s, const char *node, bool is_off); // every node of that name and all below it, whatever the clips say

void scene_tick(Scene *s, float seconds);
int scene_parts(Scene *s, MemoryPart *out); // what changes in it: how many

// How many points. root: only this part, whether it is left out or not; NULL: all that is not left out
int scene_draw(Scene *s, const char *root, ScreenPoint *out, int room);

enum { SCENE_BALL = 127 }; // the letter that is a tennis ball, on a board with lamps

#endif
