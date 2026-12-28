#include "display.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *const PLAYER[2] = { "Player1", "Player2" }, *const TAG[2] = { "Player1+", "Player2+" },
                         *const POINTS[2] = { "Points1", "Points2" }, *const SCORE_OF[2] = { "ScorePlayer1", "ScorePlayer2" };
static const char *const BALL_AT[2] = { "Player1Ball", "Player2Ball" }, *const WINNER[2] = { "Player1Winner", "Player2Winner" };

// ---- score ----

static int sets_shown(const Score *s)
{
    const int over = s->sets[0] + s->sets[1];
    return s->winner < 0 ? over + 1 : over;
}

static void show_points(Display *d, const Score *s, bool flashes)
{
    for (int who = 0; who < 2; ++who) {
        const int points = score_shown(s, who);
        char text[12] = "Ad";
        if (points != SCORE_AHEAD) snprintf(text, sizeof text, "%d", points);
        scene_text(d->scene, POINTS[who], "ScoreShape", text);
        if (!flashes)
            scene_step(d->scene, POINTS[who], STEP_END, "ChangePoint");
        else if (points != d->points[who]) {
            scene_script(d->scene, POINTS[who]);
            scene_step(d->scene, POINTS[who], STEP_PLAY, "ChangePoint");
        }
        d->points[who] = points;
    }
    if (d->server != s->server) {
        if (flashes) {
            scene_script(d->scene, "Score");
            scene_step(d->scene, "Score", STEP_BACK, "BallOn");
        }
        scene_step(d->scene, "Score", STEP_END, BALL_AT[s->server]);
        if (flashes) scene_step(d->scene, "Score", STEP_PLAY, "BallOn");
        d->server = s->server;
    }
}

static void show_games(Display *d, const Score *s)
{
    const int sets = sets_shown(s);
    for (int set = 0; set < 5; ++set) {
        const int games[2] = { s->games[0][set], s->games[1][set] };
        char part[8], text[12] = "";
        snprintf(part, sizeof part, "Game%d", set + 1);
        for (int who = 0; who < 2; ++who) {
            if (set < sets) snprintf(text, sizeof text, "%d", games[who]);
            scene_text(d->scene, part, SCORE_OF[who], text);
            scene_frame(d->scene, part, WINNER[who], games[who] > games[!who] ? 0 : 1);
        }
    }
    scene_frame(d->scene, "Score", "PointsOn", sets);
}

static void show_names(Display *d, const Match *m)
{
    for (int who = 0; who < 2; ++who) {
        char name[4] = "";
        for (int i = 0; i < 3 && m->who[who].name[i]; ++i) name[i] = (char)toupper((unsigned char)m->who[who].name[i]);
        scene_text(d->scene, "Score", who ? "PlayerName2" : "PlayerName1", name);
    }
}

static void begin_score(Display *d, const Match *m)
{
    show_names(d, m);
    d->server = -1;
    scene_step(d->scene, "Score", STEP_END, "Single");
    show_games(d, &m->score);
    show_points(d, &m->score, false);
    scene_step(d->scene, "Score", STEP_START, "BallOn");
    scene_step(d->scene, "Score", STEP_PLAY, "ScoreBoardOn");
    scene_step(d->scene, "Score", STEP_PLAY, "BallOn");
}

// Changes with every game, and with every set.
static int games_mark(const Score *s) { return score_games(s, 0) + score_games(s, 1) + 100 * sets_shown(s); }

static bool score_is_new(const Display *d, const Score *s)
{
    return d->points[0] != score_shown(s, 0) || d->points[1] != score_shown(s, 1) || d->games != games_mark(s) ||
        d->server != s->server;
}

enum { SCORE_FADE = 15 }; // a quarter second at 60 ticks per second

static void tick_score(Display *d, const Match *m)
{
    if (m->phase == MATCH_TOSS || m->phase == MATCH_RALLY) {
        if (d->score_fade < SCORE_FADE) ++d->score_fade;
    } else if (d->score_fade > 0)
        --d->score_fade;

    if (!score_is_new(d, &m->score)) return;
    show_games(d, &m->score);
    show_points(d, &m->score, true);
    d->games = games_mark(&m->score);
}

static float panel_alpha(const Display *d)
{
    if (d->scoreboard == SHOW_NEVER) return 0.0f;
    if (d->scoreboard == SHOW_ALWAYS) return 1.0f;
    return 1.0f - (float)d->score_fade / SCORE_FADE;
}

// ---- players ----

static int percent(float part) { return (int)floorf(100.0f * part); }

static int stamina_frame(const Athlete *a) { return 100 - percent(a->now.vigor); }

static void begin_player(Display *d, const Match *m, int who)
{
    static const char *const THEN[] = { "OnHidePlayerID", "OnHideStamina", "PressHold_Off" };
    const bool human = m->who[who].human;
    const int number = m->who[who].number;
    char label[8];
    snprintf(label, sizeof label, "P%d", number);
    scene_step(d->scene, PLAYER[who], STEP_END, !human ? "Color_CPU" : number == 1 ? "Color_Player1" : "Color_Player2");
    scene_step(d->scene, PLAYER[who], STEP_END, human ? "Size_Player" : "Size_CPU");
    for (int i = 0; i < 3; ++i) scene_step(d->scene, PLAYER[who], STEP_END, THEN[i]);
    scene_text(d->scene, PLAYER[who], "PlayerNumber", human ? label : m->who[!who].human || who == 0 ? "CPU1" : "CPU2");
}

// The player labels and "Until the serve" bars leave as soon as the server starts the toss.
static void tick_players(Display *d, const Match *m)
{
    const bool names = m->phase == MATCH_READY;
    const bool bars = d->bars == SHOW_ALWAYS ? m->phase != MATCH_OVER : d->bars == SHOW_UNTIL_SERVE && names;
    for (int who = 0; who < 2; ++who) {
        const char *const part = PLAYER[who], *const tag = TAG[who];
        const int frame = stamina_frame(&m->who[who]);
        if (bars != d->shows_bars) {
            scene_script(d->scene, part);
            if (bars) {
                scene_frame(d->scene, part, "StaminaAmount", percent(m->who[who].now.stamina));
                scene_wait(d->scene, part, 0.05f);
            }
            scene_step(d->scene, part, STEP_PLAY, bars ? "OnShowStamina" : "OnHideStamina");
        }
        if (names != d->shows_names) {
            scene_script(d->scene, tag);
            if (names) {
                scene_step(d->scene, tag, STEP_START, "PlayerIDCenteredOn");
                scene_wait(d->scene, tag, 0.05f);
            }
            scene_step(d->scene, tag, STEP_PLAY, names ? "OnShowPlayerID" : "OnHidePlayerID");
        }
        if (bars && (!d->shows_bars || frame != d->stamina[who])) {
            scene_frame(d->scene, part, "StaminaAnimBar", frame);
            d->stamina[who] = frame;
        }
    }
    d->shows_bars = bars;
    d->shows_names = names;
}

// ---- all of it ----

int display_open(Display *d, const void *file, size_t size, const Match *m)
{
    memset(d, 0, sizeof *d);
    if (!(d->scene = scene_open(file, size))) return 0;
    begin_score(d, m);
    d->bars = d->scoreboard = SHOW_UNTIL_SERVE;
    d->games = games_mark(&m->score);
    for (int who = 0; who < 2; ++who) begin_player(d, m, who);
    scene_leave_out(d->scene, "Icon2", true); // the other player's shot
    display_logo(d, false);
    shot_shown_open(&d->shot, d->scene);
    return 1;
}

void display_again(Display *d, const Match *m)
{
    show_names(d, m);
    for (int who = 0; who < 2; ++who) begin_player(d, m, who);
    d->score_fade = 0;
    d->shows_bars = d->shows_names = false;
    shot_shown_again(&d->shot);
}

void display_logo(Display *d, bool shows)
{
    scene_leave_out(d->scene, "Color_MiniScoreBoard_Logo", !shows);
} // with the piece of panel behind it

void display_tick(Display *d, const Match *m)
{
    tick_score(d, m);
    tick_players(d, m);
    if (m->who[0].human) shot_shown_tick(&d->shot, &m->who[0].now, m->who[1].now.struck, m->phase == MATCH_OVER);
    scene_tick(d->scene, 1.0f / 60.0f);
}

// Where in the picture a place on the court is, -1 to 1, y up.
static Spot in_picture(const Camera *c, Spot at, float shape)
{
    const Spot forward = spot_unit(spot_sub(c->target, c->eye)), right = spot_unit(spot_cross((Spot){ 0, 1, 0 }, forward)),
               up = spot_cross(forward, right);
    const Spot way = spot_sub(at, c->eye);
    const float tall = 1.0f / tanf(0.5f * c->height_angle), deep = spot_dot(way, forward);
    return (Spot){ tall / shape * spot_dot(way, right) / deep, tall * spot_dot(way, up) / deep, deep };
}

void display_draw(Display *d, const Match *m, const Camera *camera, int width, int height)
{
    enum { MOST = 12000 };

    static ScreenPoint points[MOST];
    // Metres from where a player stands: the bar is under their feet, the icon beside them, always to the same side of the court, the word above their head.
    static const float BAR = -0.4f, ICON_UP = 0.5f, ICON_ACROSS[2] = { 0.65f, 1.0f }, WORD = 2.1f, HALF_TALL = 240.0f;
    const float shape = (float)width / (float)height, wide = HALF_TALL * shape;
    for (int who = 0; who < 2; ++who) {
        const float x = 0.01f * m->who[who].place.x, z = 0.01f * m->who[who].place.z;
        const Spot icon = in_picture(camera, (Spot){ x, ICON_UP, z + ICON_ACROSS[who] }, shape),
                   word = in_picture(camera, (Spot){ x, WORD, z }, shape);
        const Spot bar = in_picture(camera, (Spot){ x, BAR, z }, shape);
        scene_put(d->scene, PLAYER[who], wide * bar.x, HALF_TALL * bar.y);
        if (who == 0) {
            scene_put(d->scene, SHOT_ICON, wide * icon.x, HALF_TALL * icon.y);
            scene_put(d->scene, SHOT_WORD, wide * word.x, HALF_TALL * word.y);
        }
    }
    scene_put(d->scene, "Score", -wide, HALF_TALL); // from the upper left corner
    scene_fade(d->scene, "Score", panel_alpha(d));
    draw_screen(points, scene_draw(d->scene, NULL, points, MOST), wide, HALF_TALL);
}
