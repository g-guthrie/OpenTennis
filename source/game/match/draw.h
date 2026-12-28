// Draws a match with OpenGL ES 3 (WebGL 2). Lengths here are metres in court space: x along the court, y up, z across,
// positive to the left of a player who looks along +x.
#ifndef GAME_DRAW_H
#define GAME_DRAW_H

#include "../screen/scene.h"
#include "model.h"

typedef struct Camera {
    Spot eye, target;
    float height_angle; // of the picture, radians
} Camera;

typedef struct DrawnModel DrawnModel; // a model whose skin and pictures are on the graphics card

bool draw_open(void); // needs a current OpenGL ES 3 context. false: the shaders do not work here
DrawnModel *draw_load(const Model *model);
void draw_unload(DrawnModel *d);

void draw_begin(const Camera *camera, int width, int height);
// bones: from performer_pose, centimetres. facing: 0 looks along +x, positive to the right.
void draw_player(const DrawnModel *model, const Bone *bones, Spot place, float facing);
void draw_ball(Spot centre, float radius);
void draw_screen_picture(const unsigned char *png, size_t size);
void draw_screen(const ScreenPoint *points, int count, float half_wide, float half_tall); // last, over everything

#endif
