#include "camera.h"

// How a camera usually stands. The numbers of TV and Zoom are the original's (Shots.bin, CameraInGameWidescreenLeftSingles);
// Middle is half-way between them. What the cameras do from there is our own.
typedef struct View {
    float looks_at;    // along the court, metres from the net: a little before it
    float back, slope; // how far from there, metres, and how steeply above, radians
    float lens;        // from top to bottom of the picture, radians
} View;

static const View VIEW[VIEWS] = {
    [VIEW_MIDDLE] = { -2.25f, 29.94f, 0.2146f, 0.2916f },
    [VIEW_MIDDLE_FAR] = { -2.25f, 32.94f, 0.2146f, 0.3210f },
    [VIEW_MIDDLE_CLOSE] = { -2.25f, 25.84f, 0.2146f, 0.2850f },
    [VIEW_TV] = { -3.0f, 31.32f, 0.2915f, 0.3250f },
    [VIEW_TV_FAR] = { -3.5f, 32.96f, 0.3465f, 0.3615f },
    [VIEW_TV_CLOSE] = { -2.25f, 33.71f, 0.2396f, 0.2685f },
    [VIEW_ZOOM] = { -1.5f, 28.75f, 0.1308f, 0.2583f },
    [VIEW_ZOOM_FAR] = { 2.0f, 32.22f, 0.1167f, 0.2992f },
    [VIEW_ZOOM_CLOSE] = { -2.0f, 24.25f, 0.1449f, 0.2787f },
};

enum { NEAR, FAR, BALL };

static const float TICK = 1.0f / 60.0f;
static const float UP = 0.115f, DOWN = 0.085f; // so far it may tilt from its usual slope

// Goes to a place softly: starts slowly, ends slowly, never overshoots. seconds: about how long it takes.
static void glide(Glide *g, float to, float seconds)
{
    const float pull = 4.0f / seconds, change = g->at - to, held = (g->speed + pull * change) * TICK, fades = expf(-pull * TICK);
    g->at = to + (change + held) * fades;
    g->speed = (g->speed - pull * held) * fades;
}

// Where somebody will be a moment from now.
static Spot ahead(FollowCamera *f, int who, Spot now, float seconds, float farthest)
{
    const Spot step = spot_sub(now, f->was[who]);
    const float SETTLES = 0.2f, JUMP = who == BALL ? 2.0f : 0.25f;
    Spot way;
    if (!f->started || spot_length(step) > JUMP)
        f->speed[who] = (Spot){ 0, 0, 0 }; // put somewhere else: a new point
    else
        f->speed[who] = spot_add(
            f->speed[who], spot_scale(spot_sub(spot_scale(step, 60.0f), f->speed[who]), who == BALL ? 1.0f : SETTLES));
    f->was[who] = now;
    way = spot_scale(f->speed[who], seconds);
    if (spot_length(way) > farthest) way = spot_scale(spot_unit(way), farthest);
    return spot_add(now, way);
}

// What has to be in the picture: points, with some room beside, below and above each.
typedef struct Kept {
    Spot at;
    float beside, below, above;
} Kept;

typedef struct Limits {
    float left, right, high, low;
} Limits; // how far aside the camera may stand, how far down it may look

static Spot stands(const View *v, float back, float aside)
{
    return (Spot){ v->looks_at - back * cosf(v->slope), back * sinf(v->slope), aside };
}

static Limits limits_from(const View *v, float back, float lens, float shape, const Kept *kept, int count)
{
    const Spot eye = stands(v, back, 0.0f);
    const float half_wide = shape * tanf(0.5f * lens);
    Limits l = { -1e3f, 1e3f, -10.0f, 10.0f };
    for (int i = 0; i < count; ++i) {
        const Kept *k = &kept[i];
        const float away = fmaxf(k->at.x - eye.x, 1.0f), room = away * half_wide - k->beside;
        l.left = fmaxf(l.left, k->at.z - room);
        l.right = fminf(l.right, k->at.z + room);
        l.high = fmaxf(l.high, atan2f(eye.y - k->at.y + k->below, away) - 0.5f * lens);
        l.low = fminf(l.low, atan2f(eye.y - k->at.y - k->above, away) + 0.5f * lens);
    }
    return l;
}

static int fits(const Limits *l) { return l->left <= l->right && l->high <= l->low; }

// More room for the picture, 0 to 1: a step back, and a wider lens.
typedef struct Room {
    float back, lens;
} Room;

static Room with_room(float back, float lens, float room)
{
    return (Room){ back * (1.0f + 0.35f * room), lens * (1.0f + 0.45f * room) };
}

// The least room with which all of it can be seen.
static float room_for(const View *v, float back, float shape, const Kept *kept, int count)
{
    float from = 0.0f, to = 1.0f;
    Room r = with_room(back, v->lens, 0.0f);
    Limits l = limits_from(v, r.back, r.lens, shape, kept, count);
    if (fits(&l)) return 0.0f;
    for (int i = 0; i < 12; ++i) {
        const float middle = 0.5f * (from + to);
        r = with_room(back, v->lens, middle);
        l = limits_from(v, r.back, r.lens, shape, kept, count);
        if (fits(&l))
            to = middle;
        else
            from = middle;
    }
    return to;
}

static float kept_between(float x, float low, float high) { return low > high ? 0.5f * (low + high) : within(x, low, high); }

enum { PLAYERS = 4 }; // of what is kept: they come first in the list, and before the ball

void choose_camera(FollowCamera *f, CameraView view) { *f = (FollowCamera){ .view = view }; }

// All that has to be in the picture now.
typedef struct Scenery {
    Kept kept[PLAYERS + 2];
    int count;
    Spot near_soon, far_soon;
} Scenery;

static Spot on_ground(Spot player) // cm; in metres, and nowhere far off the court
{
    return (Spot){ 0.01f * within(player.x, -1900, 1900), 0, 0.01f * within(player.z, -1000, 1000) };
}

static Scenery look_around(FollowCamera *f, const CameraSees *s)
{
    const float SOON = 0.45f; // seconds
    const Spot near = on_ground(s->near_player), far = on_ground(s->far_player);
    const Spot near_soon = ahead(f, NEAR, near, SOON, 2.2f), far_soon = ahead(f, FAR, far, SOON, 2.2f),
               ball_soon = ahead(f, BALL, s->ball, SOON, 8.0f);
    const bool with_ball = s->in_rally && fabsf(s->ball.x) < 17.0f && fabsf(s->ball.z) < 9.0f;
    return (Scenery){
        .kept = {
            { near, 1.0f, 0.7f, 2.0f },
            { far, 0.8f, 0.3f, 2.1f },
            { near_soon, 0.9f, 0.6f, 2.0f },
            { far_soon, 0.8f, 0.3f, 2.1f },
            { { ball_soon.x, within(ball_soon.y, 0.0f, 9.0f), ball_soon.z }, 0.4f, 0.3f, 0.4f },
            { s->ball, 0.4f, 0.3f, 0.4f },
        },
        .count = with_ball ? PLAYERS + 2 : PLAYERS,
        .near_soon = near_soon,
        .far_soon = far_soon,
    };
}

// A long rally draws it in, over some seconds; somebody at the net has it stand back, to show lobs and passing shots.
static float how_far_back(FollowCamera *f, const View *v, bool in_rally, float player_x)
{
    const float at_net = within((player_x + 8.5f) / 3.0f, 0.0f, 1.0f);
    f->rally = in_rally ? f->rally + TICK : 0.0f;
    return v->back * (1.0f - 0.07f * within((f->rally - 2.0f) / 5.0f, 0.0f, 1.0f) * (1.0f - at_net) + 0.05f * at_net);
}

typedef struct Aimed {
    float aside, down;
} Aimed;

// Where to stand and look from there, so that it is right for the room there is now, not for what it will be. The players count most.
static Aimed aim_camera(const View *v, const Room *r, float shape, const Scenery *see)
{
    const Limits all = limits_from(v, r->back, r->lens, shape, see->kept, see->count),
                 players = limits_from(v, r->back, r->lens, shape, see->kept, PLAYERS);
    const float aside = within(0.45f * see->near_soon.z + 0.15f * see->far_soon.z, -3.0f, 3.0f);
    const float down = kept_between(kept_between(v->slope, all.high, all.low), players.high, players.low);
    return (Aimed){ kept_between(kept_between(aside, all.left, all.right), players.left, players.right),
        within(down, v->slope - UP, v->slope + DOWN) };
}

Camera camera_tick(FollowCamera *f, const CameraSees *s)
{
    const View *v = &VIEW[f->view];
    const Scenery see = look_around(f, s);
    const float back = how_far_back(f, v, s->in_rally, see.near_soon.x), room = room_for(v, back, s->shape, see.kept, see.count);
    const bool starts = !f->started;
    if (starts) {
        f->back = (Glide){ back, 0 };
        f->room = (Glide){ room, 0 };
    }
    glide(&f->back, back, 2.2f);
    glide(&f->room, room, room > f->room.at ? 0.8f : 2.2f); // quickly there, slowly gone

    const Room r = with_room(f->back.at, v->lens, within(f->room.at, 0.0f, 1.0f));
    const Aimed to = aim_camera(v, &r, s->shape, &see);
    if (starts) {
        f->aside = (Glide){ to.aside, 0 };
        f->down = (Glide){ to.down, 0 };
        f->started = 1;
    }
    glide(&f->aside, to.aside, 0.7f);
    glide(&f->down, to.down, 0.6f);
    const Spot eye = stands(v, r.back, f->aside.at);
    return (Camera){
        .eye = eye, .target = spot_add(eye, (Spot){ cosf(f->down.at), -sinf(f->down.at), 0.0f }), .height_angle = r.lens
    };
}
