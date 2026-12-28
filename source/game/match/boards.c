#include "boards.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "draw.h"
#include "draw_tools.h"

static const char *const ROOT[BOARDS] = { "SpeedBoard", "ScoreBoard" };
// The players are 1 and 3; 2 and 4 would be their partners.
static const char *const BALL[2] = { "Color_Menu_Ball1", "Color_Menu_Ball3" },
                         *const SERVES[2] = { "OnServePlayer1", "OnServePlayer3" };

enum { WIDE = 640, TALL = 360 }; // points of a picture; the scenes are twice as large

static void write_number(Scene *s, const char *board, const char *tens, const char *ones, int number)
{
    scene_text(s, board, tens, (char[2]){ (char)('0' + number / 10 % 10) });
    scene_text(s, board, ones, (char[2]){ (char)('0' + number % 10) });
}

static void write_speed(Boards *b)
{
    scene_text(b->scene, ROOT[SPEED_BOARD], "SpeedN1", (char[2]){ (char)('0' + b->speed / 100 % 10) });
    write_number(b->scene, ROOT[SPEED_BOARD], "SpeedN2", "SpeedN3", b->speed);
    b->is_new[SPEED_BOARD] = true;
}

static void write_names(Boards *b, const Match *m)
{
    static const char *const NAME[2] = { "Player2NameText",
        "Player4NameText" }; // of the two lines each has, the one beside the numbers
    for (int who = 0; who < 2; ++who) {
        char name[24] = "";
        for (int i = 0; i < 23 && m->who[who].name[i]; ++i) name[i] = (char)toupper((unsigned char)m->who[who].name[i]);
        scene_text(b->scene, ROOT[SCORE_BOARD], NAME[who], name);
    }
    b->is_new[SCORE_BOARD] = true;
}

// The games of the sets that are over stand small, those of this one large.
static void write_score(Boards *b)
{
    const char *const board = ROOT[SCORE_BOARD];
    const Score *s = &b->score;
    for (int who = 0; who < 2; ++who) {
        char tens[16], ones[16];
        for (int set = 0; set < MOST_SETS; ++set) {
            char node[16], games[4];
            snprintf(node, sizeof node, "T%dPoint%dText", who + 1, set + 1);
            snprintf(games, sizeof games, "%d", set < s->set || s->winner >= 0 ? s->games[who][set] % 100 : 0);
            scene_text(b->scene, board, node, games);
        }
        snprintf(tens, sizeof tens, "T%dGameN1Text", who + 1);
        snprintf(ones, sizeof ones, "T%dGameN2Text", who + 1);
        write_number(b->scene, board, tens, ones, score_games(s, who));
        snprintf(tens, sizeof tens, "T%dPoint1N1Text", who + 1);
        snprintf(ones, sizeof ones, "T%dPoint1N2Text", who + 1);
        const int points = score_shown(s, who);
        if (points == SCORE_AHEAD) {
            scene_text(b->scene, board, tens, "A");
            scene_text(b->scene, board, ones, "D");
        } else
            write_number(b->scene, board, tens, ones, points);
    }
    for (int who = 0; who < 2; ++who) scene_frame(b->scene, board, SERVES[who], s->server == who);
    b->is_new[SCORE_BOARD] = true;
}

static void make_canvas(Boards *b, Board which)
{
    glGenTextures(1, &b->picture[which]);
    glBindTexture(GL_TEXTURE_2D, b->picture[which]);
    glTexStorage2D(GL_TEXTURE_2D, 5, GL_RGBA8, WIDE, TALL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &b->canvas[which]);
    glBindFramebuffer(GL_FRAMEBUFFER, b->canvas[which]);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, b->picture[which], 0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void boards_open(Boards *b, Scene *scene, const Match *m)
{
    *b = (Boards){ .scene = scene, .score = m->score };
    for (int i = 0; i < BOARDS; ++i) {
        make_canvas(b, (Board)i);
        scene_leave_out(scene, ROOT[i], true); // of the screen
    }
    scene_text(scene, ROOT[SPEED_BOARD], "SpeedUnit", "Mph");
    for (int who = 0; who < 2; ++who) scene_text(scene, BALL[who], "Ball1", (char[2]){ SCENE_BALL });
    write_speed(b);
    write_names(b, m);
    write_score(b);
}

void boards_again(Boards *b, const Match *m) { write_names(b, m); }

void boards_tick(Boards *b, const Match *m)
{
    const float MILES = 0.621371f;
    const float speed = m->view.ball_speed; // 0 until the serve is struck
    if (speed > 0.0f && b->waits_for_serve) {
        b->speed = (int)(MILES * speed);
        write_speed(b);
    }
    b->waits_for_serve = speed == 0.0f;
    if (memcmp(&b->score, &m->score, sizeof b->score)) {
        b->score = m->score;
        write_score(b);
    }
}

MemoryPart boards_part(Boards *b) { return (MemoryPart){ b, offsetof(Boards, painted) }; }

void boards_draw(Boards *b)
{
    enum { MOST = 600 };

    static ScreenPoint points[MOST];
    if (b->painted.speed != b->speed) b->is_new[SPEED_BOARD] = true;
    if (memcmp(&b->painted.score, &b->score, sizeof b->score)) b->is_new[SCORE_BOARD] = true;
    b->painted.speed = b->speed;
    b->painted.score = b->score;
    for (int i = 0; i < BOARDS; ++i) {
        if (!b->is_new[i]) continue;
        glBindFramebuffer(GL_FRAMEBUFFER, b->canvas[i]);
        glViewport(0, 0, WIDE, TALL);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        draw_screen(points, scene_draw(b->scene, ROOT[i], points, MOST), WIDE, TALL);
        glBindTexture(GL_TEXTURE_2D, b->picture[i]);
        glGenerateMipmap(GL_TEXTURE_2D);
        b->is_new[i] = false;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
