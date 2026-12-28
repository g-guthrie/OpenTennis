// What the files that draw share: programs, pictures, the camera of this frame, and shadows.
#ifndef GAME_DRAW_TOOLS_H
#define GAME_DRAW_TOOLS_H

#include <stddef.h>

#include <GLES3/gl3.h>

#include "../player/bones.h"

// Both are given the sun, the camera and `light`. 0: does not work here
GLuint draw_program(const char *vertex, const char *fragment);
void draw_use(GLuint program);

typedef struct Daylight {
    float sun[3], on_players[3], on_stadium[3];
} Daylight; // which way the sun is, of length 1, and its light

void draw_daylight(const Daylight *d);

GLuint draw_picture(
    const unsigned char *bytes, size_t size, bool is_colour); // a file; grey until it is unpacked. NULL: plain white

// What the platform has to do for it, now or a little later: unpack the picture into the texture, and make its smaller copies.
void picture_unpacks(GLuint texture, const unsigned char *bytes, size_t size, bool is_colour);

const float *draw_camera(void); // court space to the picture, by columns
Spot draw_eye(void);

void draw_see_through(bool yes); // what comes next lets shine through what is there, and hides nothing

// Shadows are the same shapes laid flat on the court. Between these two calls no spot is darkened twice.
void draw_begin_shadow(void);
void draw_end_shadow(void);

#endif
