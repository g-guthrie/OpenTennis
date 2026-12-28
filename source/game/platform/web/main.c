// The match in a browser: files, keys, clock and picture. Everything else is portable C.
#include <stdio.h>
#include <GLES3/gl3.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#include <stdlib.h>
#include <string.h>

#include "../../match/boards.h"
#include "../../match/camera.h"
#include "../../match/display.h"
#include "../../match/glow.h"
#include "../../match/match.h"
#include "../../match/online.h"
#include "../../match/sounds.h"
#include "../../match/stadium.h"
#include "../../play/roster.h"
#include "../../player/recording.h"

enum {
    KEY_UP = 1,
    KEY_DOWN = 2,
    KEY_LEFT = 4,
    KEY_RIGHT = 8,
    KEY_FLAT = 16,
    KEY_TOPSPIN = 32,
    KEY_SLICE = 64,
    KEY_LOB = 128,
    KEY_TO_NET = 256,
    KEY_TO_BASELINE = 512,
    KEY_DROP = 1024
};

static Match match;        // as it is played: on both computers the same
static Match from_far;     // the same, as the far player sees it
static const Match *shown; // one of the two
static int seat;           // who sits at this screen: 0 the near one, 1 the far one
static Entrant entrants[2];
static CourtFiles court_files;

static struct Body {
    Model model;
    DrawnModel *drawn;
    const void *bytes;
} bodies[2];

static FollowCamera follows;
static Camera camera;
static double last_time, owed;
static bool paused;
static Display display;
static Boards boards;
static int ticks;
static Sounds sounds;
static Roster roster;
static char trouble[LONGEST_TROUBLE]; // why the match could not start, when a file is to blame
static const void *stadium_bytes;
static Lab lab; // the new game; the original, if it is not on
static int shots_noted[2];
static Glow glow;
static bool ball_glows;
static bool waits_for_movements; // one was wanted that has not arrived: the picture stands until it has
static Online online;            // two people, each at a screen of his own; it plays only while both are there
static float pace = 1.0f;        // of the clock: whoever is ahead of the other one goes a little slower

// What the menu says. It is no part of a tick, and stays when one is played again.
static struct {
    CameraView view;
    DisplayMode bars, scoreboard;
} chosen;

EM_JS(unsigned, keys_now, (void), { return Module.keysNow(); }); // what is pressed at this screen
EM_JS(void, unpacks_picture, (unsigned texture, const unsigned char *bytes, size_t size, int is_colour),
    { Pictures.comes(texture, HEAPU8.slice(bytes, bytes + size), !!is_colour); });

void picture_unpacks(GLuint texture, const unsigned char *bytes, size_t size, bool is_colour)
{
    unpacks_picture(texture, bytes, size, is_colour);
}

EM_JS(void, show_call, (const char *call), { Module.showCall(UTF8ToString(call)); });

EM_JS(void, shot_noted, (int who, const float *numbers, int count),
    { Notes.shot(who, Array.from(HEAPF32.subarray(numbers >> 2, (numbers >> 2) + count))); });
EM_JS(void, point_noted, (int winner), { Notes.point(winner); });

EM_JS(void, plays_sound, (const char *name, float loud, float side), { Sound.plays(UTF8ToString(name), loud, side); });
EM_JS(void, sound_goes_on, (const char *name, float loud), { Sound.goes_on(UTF8ToString(name), loud); });
EM_JS(void, sound_fades, (const char *name), { Sound.fades(UTF8ToString(name)); });
EM_JS(void, says_sound, (const char *name, float after), { Sound.says(UTF8ToString(name), after); });
EM_JS(void, sound_forgets, (void), { Sound.forgets(); });

// A tick that is played again is not heard again.
static bool is_new(const char *what) { return !online.play || online_is_new(&online, what); }

void sound_plays(const char *name, float loud, float side)
{
    if (is_new(name)) plays_sound(name, loud, side);
}

void sound_says(const char *name, float after)
{
    if (is_new(name)) says_sound(name, after);
}

static float picture_shape(void)
{
    int width, height;
    emscripten_get_canvas_element_size("#canvas", &width, &height);
    return height > 0 ? (float)width / (float)height : 1.0f;
}

static CourtPad pad_of(unsigned k)
{
    // The lower 11 bits stay keyboard-compatible. Two optional signed axes
    // travel with the input tick, including online replay and prediction.
    const bool analog = (k & (1u << 27)) != 0;
    return (CourtPad){ .right = analog ? ((int)((k >> 11) & 255) - 127) / 127.f : (float)(!!(k & KEY_RIGHT) - !!(k & KEY_LEFT)),
        .up = analog ? ((int)((k >> 19) & 255) - 127) / 127.f : (float)(!!(k & KEY_UP) - !!(k & KEY_DOWN)),
        .flat = k & KEY_FLAT,
        .topspin = k & KEY_TOPSPIN,
        .slice = k & KEY_SLICE,
        .lob = k & KEY_LOB,
        .drop = k & KEY_DROP,
        .to_net = k & KEY_TO_NET,
        .to_baseline = k & KEY_TO_BASELINE };
}

static void camera_moves(void)
{
    const CameraSees sees = { shown->who[0].place, shown->who[1].place, shown->ball_place, shown->view.phase == COURT_RALLIES,
        picture_shape() };
    camera = camera_tick(&follows, &sees);
}

static void looks(void)
{
    if (seat) from_far = match_turned(&match);
    shown = seat ? &from_far : &match;
}

// The page keeps the statistics: notes.js, which knows the numbers in this order.
static void tells_notes(bool was_over)
{
    for (int i = 0; i < 2; ++i) {
        const ShotNote *s = court_note(match.court, i);
        if (s->count == shots_noted[i]) continue;
        shots_noted[i] = s->count;
        const float numbers[] = { (float)s->kind, s->is_serve, s->is_return, s->is_volley, s->is_smash, s->is_power,
            (float)s->ticks_there_were, (float)s->ticks_held, s->loaded, s->pace, s->from_height, s->speed, s->over_net, s->lift,
            s->timing, s->quality, s->deep, (float)s->fate, s->window, s->suits, s->borrowed, s->aside };
        if (is_new(i ? "note 2" : "note 1")) shot_noted(i ^ seat, numbers, sizeof numbers / sizeof *numbers);
        glow_begins(&glow, (Kind)s->kind, s->is_power);
    }
    if (match.phase == MATCH_OVER && !was_over && is_new("point"))
        point_noted(match.view.winner < 0 ? -1 : match.view.winner ^ seat);
}

static void as_chosen(void)
{
    if (follows.view != chosen.view) choose_camera(&follows, chosen.view);
    display.bars = chosen.bars;
    display.scoreboard = chosen.scoreboard;
}

static bool plays(const unsigned keys[2]) // a tick, and all that comes of it. false: a movement has not arrived
{
    as_chosen();
    const CourtPad pads[2] = { pad_of(keys[0]), pad_of(keys[1]) };
    const bool was_over = match.phase == MATCH_OVER;
    match_tick(&match, pads);
    tells_notes(was_over);
    looks();
    if (match.phase == MATCH_READY || match.phase == MATCH_TOSS) glow_ends(&glow);
    glow_tick(&glow, shown->ball_place);
    if (recording_was_missing) {
        recording_was_missing = false;
        waits_for_movements = true;
        if (online.play) return false;
    }
    display_tick(&display, shown);
    boards_tick(&boards, shown);
    ++ticks;
    sounds_tick(&sounds, shown, stadium_surface() == SURFACE_CLAY);
    camera_moves();
    return true;
}

// ---- what is seen of a wrong guess ----

// The ball, or the other player, is suddenly elsewhere: it is drawn on its way there.
typedef struct Shift {
    Spot seen, step, off; // off: from where it is
} Shift;

static Shift ball_shift, other_shift;
static Match drawn;

static Spot shifts(Shift *d, Spot is, bool has_jumped, float most)
{
    const float FADES = 0.8f;
    d->off = has_jumped ? spot_sub(spot_add(d->seen, d->step), is) : spot_scale(d->off, FADES);
    if (spot_length(d->off) > most) d->off = (Spot){ 0 };
    const Spot now = spot_add(is, d->off);
    d->step = spot_sub(now, d->seen);
    return d->seen = now;
}

static bool tick(void) // false: not yet
{
    if (!online.play) return plays((unsigned[2]){ keys_now(), 0 });
    const int corrections = online.went_back;
    if (!online_goes(&online, keys_now())) return false;
    const bool has_jumped = online.went_back > corrections;
    drawn = *shown;
    drawn.ball_place = shifts(&ball_shift, shown->ball_place, has_jumped, 2.0f);
    drawn.who[1].place = shifts(&other_shift, shown->who[1].place, has_jumped, 200.0f);
    return true;
}

EMSCRIPTEN_KEEPALIVE void draw(void)
{
    int width, height;
    emscripten_get_canvas_element_size("#canvas", &width, &height);
    const Match *m = online.play ? &drawn : shown;
    boards_draw(&boards);
    draw_begin(&camera, width, height);
    stadium_draw(&(StadiumLive){ boards.picture[SPEED_BOARD], boards.picture[SCORE_BOARD], ticks });
    for (int i = 1; i >= 0; --i) { // the far one first
        const Athlete *p = &m->who[i];
        draw_player(bodies[seat ? !i : i].drawn, p->bones, spot_scale(p->place, 0.01f), p->facing);
    }
    draw_ball(m->ball_place, 0.033f);
    stadium_draw_net();
    if (ball_glows) glow_draw(&glow);
    display_draw(&display, m, &camera, width, height);
    show_call(m->call);
}

static void frame(void)
{
    double now = emscripten_get_now(), step = 1000.0 / 60.0;
    owed += (now - last_time) * pace;
    last_time = now;
    if (paused || waits_for_movements) {
        owed = 0;
        return;
    }
    if (owed > 5 * step) owed = 5 * step; // after a pause, do not race to catch up
    if (owed < step * 0.75) return;
    bool has_moved = false;
    while (owed >= step * 0.75 && tick()) {
        has_moved = true;
        owed -= step;
    }
    if (owed > step) owed = step; // the other one was late: nothing to catch up with
    if (has_moved && !waits_for_movements) draw();
}

// ---- what the menu asks for ----

// So many bytes of the movements have arrived; 0: all.
EMSCRIPTEN_KEEPALIVE void movements_arrived(int bytes)
{
    court_filled(match.court, (size_t)bytes);
    waits_for_movements = false;
}

EMSCRIPTEN_KEEPALIVE void choose_view(int view)
{
    chosen.view = (CameraView)(view >= 0 && view < VIEWS ? view : 0);
    choose_camera(&follows, chosen.view);
    camera_moves();
    draw();
}

// The bytes are ours from then on.
static bool goes_to_stadium(const void *bytes, size_t size)
{
    if (!stadium_open(bytes, size)) return false;
    free((void *)stadium_bytes);
    stadium_bytes = bytes;
    court_clay(match.court, stadium_surface() == SURFACE_CLAY);
    return true;
}

EMSCRIPTEN_KEEPALIVE int change_court(const void *bytes, int size)
{
    if (!goes_to_stadium(bytes, (size_t)size)) return 0;
    draw();
    return 1;
}

EMSCRIPTEN_KEEPALIVE void assist_movement(int yes) { court_assists(match.court, 0, yes != 0); }

// The original, or the new game by the numbers lab_takes() was given last.
EMSCRIPTEN_KEEPALIVE void play_new_game(int yes)
{
    lab.is_on = yes != 0;
    court_plays(match.court, &lab);
}

// ---- the numbers of the new game (lab.js) ----

static char lab_words[1 << 17];

// All that can be set, a line each, as lab_write() has it. The page writes its settings into the same room, and has them taken.
EMSCRIPTEN_KEEPALIVE char *lab_lists(void)
{
    lab_write(lab_words, sizeof lab_words);
    return lab_words;
}

EMSCRIPTEN_KEEPALIVE int lab_takes(void) // what is not among them is as usual; 0: there is a line it does not know
{
    const bool is_on = lab.is_on;
    lab = lab_usual();
    lab.is_on = is_on;
    lab_words[sizeof lab_words - 1] = 0;
    const bool is_fine = lab_read(&lab, lab_words);
    court_plays(match.court, &lab);
    return is_fine;
}

// A shot as it would fly. x below 0 and z: where it is hit from, cm; costs: of bad timing; rating: 0 to 100; vigor: 1 rested to 0.
// Returned: how many points there are, speed, height over the net, spin, strength; the middle of the cluster, behind the net and aside, and
// its spread; how fast his shots turn out, slowest and fastest, beside this one; then the points, a tick apart.
EMSCRIPTEN_KEEPALIVE const float *lab_flies_from(int shot, float along, float x, float z, float height, float charge, float red,
    float incoming, float costs, float rating, float vigor)
{
    enum { HEAD = 11, MOST = 400 };

    const float STATURE = 185;
    static float out[HEAD + 3 * MOST];
    static Spot points[MOST];
    const float skill = lab_skill(&lab, roster_skill("forehand", rating), vigor);
    const LabPace pace = lab_pace(&lab, skill);
    const float middle = lab_pace_drawn(&pace, 0);
    const LabStrike how = { .charge = charge,
        .red = red,
        .height = height / STATURE,
        .costs = costs,
        .precise = 1,
        .skill = skill,
        .incoming = incoming,
        .pace = middle };
    LabFlight f;
    LabCluster to;
    const int count = court_lab_flight(
        match.court, shot, (LabAim){ along, 1, false }, (Spot){ x, height, z }, &how, &f, &to, points, MOST);
    const float head[HEAD] = { (float)count, f.speed, f.clearance, f.turns, f.strength, to.middle.x, to.middle.z, to.depth,
        to.side, pace.slowest / middle, pace.fastest / middle };
    memcpy(out, head, sizeof head);
    memcpy(out + HEAD, points, sizeof *points * (size_t)count);
    return out;
}

EMSCRIPTEN_KEEPALIVE void choose_bars(int bars) { display.bars = chosen.bars = (DisplayMode)bars; }

EMSCRIPTEN_KEEPALIVE void glow_ball(int yes)
{
    ball_glows = yes != 0;
    if (paused) draw();
}

EMSCRIPTEN_KEEPALIVE void choose_scoreboard(int mode)
{
    display.scoreboard = chosen.scoreboard = (DisplayMode)mode;
    if (paused) draw();
}

static void first_tick(void)
{
    online_end(&online);
    pace = 1.0f;
    looks();
    display_again(&display, shown);
    boards_again(&boards, shown);
    sound_forgets();
    sounds_begin(&sounds, shown);
    tick();
    draw();
}

// who: 0 the near one. pro: of the roster. The model's bytes are ours from then on. play_again has to follow.
EMSCRIPTEN_KEEPALIVE int change_player(int who, int pro, const void *bytes, int size)
{
    struct Body *body = &bodies[who];
    Model model;
    if (pro < 0 || pro >= roster.count || !model_open(&model, bytes, (size_t)size)) return 0;
    entrants[who] = (Entrant){ roster.name[pro], &roster.who[pro] };
    if (!match_changes(&match, who, &entrants[who])) return 0;
    shots_noted[who] = 0;
    draw_unload(body->drawn);
    model_close(&body->model);
    free((void *)body->bytes);
    *body = (struct Body){ .model = model, .bytes = bytes };
    return (body->drawn = draw_load(&body->model)) != NULL;
}

EMSCRIPTEN_KEEPALIVE void play_again(int from_the_start)
{
    if (from_the_start)
        match_restarts(&match);
    else
        match_again(&match);
    first_tick();
}

// A match from its first ball. With the same seed, players, court and assists it is the same one in two windows.
// It goes by what play_new_game was told last.
// my_seat: 0 near, 1 far. humans, assists: 1 for the near one, 2 for the far one, 3 for both.
EMSCRIPTEN_KEEPALIVE int new_match(int my_seat, unsigned seed, int humans, int assists)
{
    match_close(&match);
    if (!match_open(&match, &court_files, entrants, (bool[2]){ humans & 1, (humans & 2) != 0 }, seed, trouble)) return 0;
    for (int i = 0; i < 2; ++i) court_assists(match.court, i, (assists >> i & 1) != 0);
    court_clay(match.court, stadium_surface() == SURFACE_CLAY);
    court_plays(match.court, &lab);
    shots_noted[0] = shots_noted[1] = 0;
    if (seat != my_seat) choose_camera(&follows, follows.view);
    seat = my_seat;
    first_tick();
    return 1;
}

// ---- two computers (link.js, match/online.h) ----

static unsigned mark_now(void) { return match_mark(&match); }

// From here on the two play together. new_match() has to come before it, on both with the same numbers.
EMSCRIPTEN_KEEPALIVE int play_online(void)
{
    MemoryPart parts[MOST_PARTS];
    int count = match_parts(&match, parts);
    count += scene_parts(display.scene, parts + count);
    const MemoryPart own[] = { { &display, sizeof display }, boards_part(&boards), { &sounds, sizeof sounds },
        { &glow, sizeof glow }, { &follows, sizeof follows }, { &camera, sizeof camera }, { &ticks, sizeof ticks },
        { shots_noted, sizeof shots_noted } };
    memcpy(parts + count, own, sizeof own);
    drawn = *shown;
    ball_shift = (Shift){ .seen = shown->ball_place };
    other_shift = (Shift){ .seen = shown->who[1].place };
    return online_begin(&online, seat, parts, count + (int)(sizeof own / sizeof *own), plays, mark_now);
}

EMSCRIPTEN_KEEPALIVE void hear_keys(int from, const unsigned *keys, int count) { online_hears(&online, from, keys, count); }

EMSCRIPTEN_KEEPALIVE int tell_keys(int from, unsigned *keys) { return online_tells(&online, from, keys); }

EMSCRIPTEN_KEEPALIVE int ticks_heard(void) { return online.heard; }

EMSCRIPTEN_KEEPALIVE int ticks_sent(void) { return online.sent; }

EMSCRIPTEN_KEEPALIVE int mark_at(int at, unsigned *mark) { return online_marked(&online, at, mark); }

EMSCRIPTEN_KEEPALIVE int times_put_right(void) { return online.went_back; }

EMSCRIPTEN_KEEPALIVE void keep_pace(float p) { pace = p; }

// ---- for tests, from the browser's console ----

EMSCRIPTEN_KEEPALIVE void pause_match(int yes) { paused = yes; }

EMSCRIPTEN_KEEPALIVE void look(float x, float y, float z, float to_x, float to_y, float to_z, float height_angle)
{
    camera = (Camera){ { x, y, z }, { to_x, to_y, to_z }, height_angle };
    draw();
}

EMSCRIPTEN_KEEPALIVE void show_logo(int yes) { display_logo(&display, yes != 0); }

EMSCRIPTEN_KEEPALIVE void run_ticks(int count)
{
    while (count-- > 0 && tick()) {}
    draw();
}

// Read the exact same local player and charge that the court HUD shows.
EMSCRIPTEN_KEEPALIVE float touch_meter(int threshold)
{
    if (!shown) return 0;
    const CourtPlayer *p = &shown->who[0].now;
    return threshold ? p->red_from : p->charge;
}

EMSCRIPTEN_KEEPALIVE float state(int what)
{
    const Athlete *a = &match.who[what / 10 % 2];
    switch (what % 10) {
    case 0: return a->place.x;
    case 1: return a->place.z;
    case 2: return (float)match.phase;
    case 3: return (float)match.view.hitter;
    case 4: return (float)match.view.tick;
    case 5: return a->now.aims ? 1.0f : 0.0f;
    case 6: return match.view.miss;
    case 7: return match.ball_place.x;
    case 8: return match.ball_place.z;
    case 9: return match.view.ball_speed;
    default: return 0.0f;
    }
}

// ---- the start ----

static bool open_picture(void)
{
    EmscriptenWebGLContextAttributes want;
    emscripten_webgl_init_context_attributes(&want);
    want.majorVersion = 2;
    want.stencil = want.antialias = want.depth = 1;
    want.alpha = 0;
    want.preserveDrawingBuffer = 1;
    want.powerPreference = EM_WEBGL_POWER_PREFERENCE_HIGH_PERFORMANCE;
    const EMSCRIPTEN_WEBGL_CONTEXT_HANDLE picture = emscripten_webgl_create_context("#canvas", &want);
    return picture > 0 && emscripten_webgl_make_context_current(picture) == EMSCRIPTEN_RESULT_SUCCESS;
}

// The files start_match() is given, in this order.
enum { NEAR, FAR, MOVES, RECORDINGS, SCREEN_SCENES, ROSTER, ACTIONS, TUNING, SHOT_LIST, TARGETS, SWINGS, STADIUM };

EMSCRIPTEN_KEEPALIVE const char *what_is_wrong(void) { return trouble; }

typedef enum Started {
    STARTED,
    NO_PICTURE,
    NO_SHADERS,
    BAD_MODEL,
    BAD_RULES,
    NO_MODEL,
    BAD_SCENES,
    BAD_ROSTER,
    BAD_STADIUM
} Started;

// human: whether the near player is played with the keys
EMSCRIPTEN_KEEPALIVE Started start_match(const void *const *files, const int *sizes, int human)
{
#define FILE_TEXT(which) { files[which], (size_t)sizes[which] }
    court_files = (CourtFiles){ .players = { files[MOVES], (size_t)sizes[MOVES], files[RECORDINGS] },
        .rules = { .actions = FILE_TEXT(ACTIONS),
            .tuning = FILE_TEXT(TUNING),
            .shots = FILE_TEXT(SHOT_LIST),
            .targets = FILE_TEXT(TARGETS),
            .swings = FILE_TEXT(SWINGS) } };
#undef FILE_TEXT
    if (!open_picture()) return NO_PICTURE;
    if (!draw_open() || !glow_open()) return NO_SHADERS;
    if (!read_roster(&roster, files[ROSTER], (size_t)sizes[ROSTER]) || roster.count < 2) {
        snprintf(trouble, sizeof trouble, "players.txt, line %d is not understood", roster.bad_line);
        return BAD_ROSTER;
    }
    for (int i = 0; i < 2; ++i) { // the first two of the file
        struct Body *body = &bodies[i];
        body->bytes = files[NEAR + i];
        if (!model_open(&body->model, body->bytes, (size_t)sizes[NEAR + i])) return BAD_MODEL;
        if (!(body->drawn = draw_load(&body->model))) return NO_MODEL;
        entrants[i] = (Entrant){ roster.name[i], &roster.who[i] };
    }
    const unsigned seed = (unsigned)(emscripten_random() * 16777216.0f) + 1u;
    if (!match_open(&match, &court_files, entrants, (bool[2]){ human != 0, false }, seed, trouble)) return BAD_RULES;
    if (!goes_to_stadium(files[STADIUM], (size_t)sizes[STADIUM])) return BAD_STADIUM;
    looks();
    if (!display_open(&display, files[SCREEN_SCENES], (size_t)sizes[SCREEN_SCENES], shown)) return BAD_SCENES;
    size_t size;
    const unsigned char *sheet = scene_picture(display.scene, &size);
    draw_screen_picture(sheet, size);
    boards_open(&boards, display.scene, shown);
    sounds_begin(&sounds, shown);
    tick();
    last_time = emscripten_get_now();
    emscripten_set_main_loop(frame, 0, 0);
    return STARTED;
}
