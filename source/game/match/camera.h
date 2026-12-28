// The cameras of the match: three ways to look at it, each from three distances.
// They never turn aside: they move, like one on a crane.
// They go ahead of whoever runs, keep the ball in the picture, come closer in a long rally and stand back for play at the net.
// For more room, as under a lob, they step back and open the lens, some of each.
#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H

#include "../player/bones.h"
#include "draw.h"

typedef enum CameraView {
    VIEW_MIDDLE,
    VIEW_MIDDLE_FAR,
    VIEW_MIDDLE_CLOSE,
    VIEW_TV,
    VIEW_TV_FAR,
    VIEW_TV_CLOSE,
    VIEW_ZOOM,
    VIEW_ZOOM_FAR,
    VIEW_ZOOM_CLOSE,
    VIEWS
} CameraView;

typedef struct CameraSees {
    Spot near_player, far_player; // centimetres
    Spot ball;                    // metres
    int in_rally;
    float shape; // of the picture: width / height
} CameraSees;

typedef struct Glide {
    float at, speed;
} Glide;

typedef struct FollowCamera {
    CameraView view;
    Glide back, room, aside, down; // metres from what it looks at; 0 to 1; metres to the left; radians below level
    Spot was[3], speed[3];         // of the near player, the far one and the ball
    float rally;                   // seconds
    int started;
} FollowCamera;

void choose_camera(FollowCamera *f, CameraView view);     // jumps there
Camera camera_tick(FollowCamera *f, const CameraSees *s); // once a tick

#endif
