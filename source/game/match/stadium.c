#include "stadium.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "draw_tools.h"
#include "stadium_shaders.h"

typedef enum PartMode { SOLID, CUT_OUT, SEE_THROUGH } PartMode;

typedef enum PartKind {
    SCENE,
    SKY,
    NET,
    PEOPLE,
    PEOPLE_BEHIND,
    SPEED_BOARD_LIGHT,
    SCORE_BOARD_LIGHT
} PartKind; // behind: the judges at the back of the near player

// The file: a Head, then its tables in this order, then the pictures one after another.
typedef struct Head {
    char name[4];
    unsigned version, corners, indices, parts, pictures, kinds, seats, slides;
    int surface;
    float near_wall; // behind the near player. A camera behind it looks through it, and through whoever sits there
    Daylight daylight;
} Head;

typedef struct Corner {
    float place[3];
    signed char normal[4];
    float uv[2];
    unsigned short light_uv[2];
    unsigned char colour[4];
} Corner;

typedef struct Part {
    unsigned first_index, index_count;
    int colour_picture, soft_picture, sun_picture; // -1: none. soft: light from the sky and from around. sun: where it shines
    PartMode mode;
    PartKind kind;
    int two_sided;
    float colour[4];
    int slide; // -1: its picture stays where it is
} Part;

typedef struct Slide { // a picture that wanders along its surface, over and over
    unsigned ticks, count;

    struct {
        float tick, u;
    } key[8];
} Slide;

typedef struct Kind { // one spectator's body in one pose, and the seats where it sits
    unsigned first_index, index_count;
    int picture;
    unsigned first_seat, seat_count;
} Kind;

typedef struct Seat {
    float place[3], facing, tall, deep;
    unsigned char look[2], light[6]; // look: which of the picture's four people. light: sun, 0, soft light, 0
} Seat;

typedef struct PictureAt {
    unsigned offset, size;
} PictureAt;

static const Head *head;
static const Part *parts;
static const Kind *kinds;
static const Seat *seats;
static const Slide *slides;
static GLuint shape, crowd_shape, buffer[2], seat_buffer, scene_program, crowd_program, sky_program, lamp_program, *pictures,
    white;
static Seat *seen;           // the seats in this frame's picture, kind after kind
static unsigned *seen_count; // of each kind
static float seen_from[16];
static int tick;     // of the match, in this frame
static GLuint lamps; // 0, or what a live board shows, instead of a picture of the stadium

static GLint uniform(GLuint program, const char *name) { return glGetUniformLocation(program, name); }

static void describe(GLuint at, int size, GLenum type, GLboolean from_0_to_1, size_t row, size_t offset)
{
    glEnableVertexAttribArray(at);
    glVertexAttribPointer(at, size, type, from_0_to_1, (GLsizei)row, (const void *)offset);
}

static void describe_seats(size_t first)
{
    const size_t row = sizeof(Seat), at = first * row;
    describe(5, 4, GL_FLOAT, GL_FALSE, row, at + offsetof(Seat, place));
    describe(6, 2, GL_FLOAT, GL_FALSE, row, at + offsetof(Seat, tall));
    describe(7, 4, GL_UNSIGNED_BYTE, GL_TRUE, row, at + offsetof(Seat, look));
    describe(8, 4, GL_UNSIGNED_BYTE, GL_TRUE, row, at + offsetof(Seat, light) + 2);
}

static void load_pictures(const PictureAt *at, const unsigned char *bytes)
{
    unsigned char *is_light = calloc(head->pictures + 1, 1);
    for (unsigned i = 0; is_light && i < head->parts; ++i) {
        if (parts[i].soft_picture >= 0) is_light[parts[i].soft_picture] = 1;
        if (parts[i].sun_picture >= 0) is_light[parts[i].sun_picture] = 1;
    }
    for (unsigned i = 0; i < head->pictures; ++i) {
        const int light = is_light && is_light[i];
        pictures[i] = draw_picture(bytes + at[i].offset, at[i].size, !light);
        // The light of many surfaces lies side by side in one picture: seen small, they must not run into each other.
        if (light) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 2);
    }
    free(is_light);
}

static void close_stadium(void)
{
    for (unsigned i = 0; i < head->pictures; ++i)
        if (pictures[i] != white) glDeleteTextures(1, &pictures[i]);
    glDeleteBuffers(2, buffer);
    glDeleteBuffers(1, &seat_buffer);
    glDeleteVertexArrays(1, &shape);
    glDeleteVertexArrays(1, &crowd_shape);
    free(pictures);
    free(seen);
    free(seen_count);
    memset(seen_from, 0, sizeof seen_from);
    head = NULL;
}

Surface stadium_surface(void) { return (Surface)head->surface; }

static bool make_programs(void)
{
    if (scene_program) return true;
    scene_program = draw_program(SCENE_VERTEX, SCENE_FRAGMENT);
    crowd_program = draw_program(CROWD_VERTEX, CROWD_FRAGMENT);
    sky_program = draw_program(SCENE_VERTEX, SKY_FRAGMENT);
    lamp_program = draw_program(SCENE_VERTEX, LAMP_FRAGMENT);
    white = draw_picture(NULL, 0, 0);
    return scene_program && crowd_program && sky_program && lamp_program;
}

static void describe_corners(bool of_crowd)
{
    const size_t row = sizeof(Corner);
    describe(0, 3, GL_FLOAT, GL_FALSE, row, offsetof(Corner, place));
    describe(1, 3, GL_BYTE, GL_TRUE, row, offsetof(Corner, normal));
    describe(2, 2, GL_FLOAT, GL_FALSE, row, offsetof(Corner, uv));
    if (of_crowd) return;
    describe(3, 2, GL_UNSIGNED_SHORT, GL_TRUE, row, offsetof(Corner, light_uv));
    describe(4, 4, GL_UNSIGNED_BYTE, GL_TRUE, row, offsetof(Corner, colour));
}

// The crowd's figures lie among the same corners, and are drawn many times each.
static void make_shapes(const Corner *corners, const unsigned *indices)
{
    glGenBuffers(2, buffer);
    glGenBuffers(1, &seat_buffer);
    glGenVertexArrays(1, &shape);
    glGenVertexArrays(1, &crowd_shape);
    glBindVertexArray(shape);
    glBindBuffer(GL_ARRAY_BUFFER, buffer[0]);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer[1]);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(head->corners * sizeof *corners), corners, GL_STATIC_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(head->indices * sizeof *indices), indices, GL_STATIC_DRAW);
    describe_corners(false);
    glBindVertexArray(crowd_shape);
    glBindBuffer(GL_ARRAY_BUFFER, buffer[0]);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer[1]);
    describe_corners(true);
    for (GLuint i = 5; i < 9; ++i) glVertexAttribDivisor(i, 1);
}

// The file: a head, and one table after another.
int stadium_open(const void *bytes, size_t size)
{
    const Head *h = bytes;
    if (size < sizeof *h || memcmp(h->name, "TS4S", 4) != 0 || h->version != 3) return 0;
    const Corner *corners = (const Corner *)(h + 1);
    const size_t tables = sizeof *h + h->corners * sizeof *corners + h->indices * sizeof(unsigned) + h->parts * sizeof *parts +
        h->kinds * sizeof *kinds + h->seats * sizeof *seats + h->slides * sizeof *slides + h->pictures * sizeof(PictureAt);
    if (size < tables) return 0;
    if (head) close_stadium();
    pictures = calloc(h->pictures + 1, sizeof *pictures);
    seen = calloc(h->seats + 1, sizeof *seen);
    seen_count = calloc(h->kinds + 1, sizeof *seen_count);
    if (!make_programs() || !pictures || !seen || !seen_count) return 0;

    const unsigned *indices = (const unsigned *)(corners + h->corners);
    parts = (const Part *)(indices + h->indices);
    kinds = (const Kind *)(parts + h->parts);
    seats = (const Seat *)(kinds + h->kinds);
    slides = (const Slide *)(seats + h->seats);
    head = h;
    draw_daylight(&h->daylight);
    load_pictures((const PictureAt *)(slides + h->slides), (const unsigned char *)bytes + tables);
    make_shapes(corners, indices);
    return 1;
}

static void bind_picture(GLenum unit, int picture)
{
    glActiveTexture(unit);
    glBindTexture(GL_TEXTURE_2D, picture < 0 ? white : pictures[picture]);
}

static float slid(const Slide *s, int tick)
{
    const float t = (float)(tick % (int)s->ticks);
    unsigned i = 1;
    while (i + 1 < s->count && s->key[i].tick < t) ++i;
    const float from = s->key[i - 1].tick, share = (t - from) / (s->key[i].tick - from);
    return s->key[i - 1].u + (share < 1.0f ? share : 1.0f) * (s->key[i].u - s->key[i - 1].u);
}

static void draw_parts(GLuint program, PartKind kind, PartMode mode, float shadow)
{
    draw_use(program);
    glUniform1i(uniform(program, "uColourPicture"), 0);
    glUniform1i(uniform(program, "uSoftPicture"), 1);
    glUniform1i(uniform(program, "uSunPicture"), 2);
    glUniform1f(uniform(program, "uShadow"), shadow);
    glUniform1f(uniform(program, "uCutOut"), mode == CUT_OUT ? 0.45f : 0.0f);
    glUniform1f(uniform(program, "uSeenFrom"), draw_eye().x < head->near_wall ? head->near_wall : -1e6f);
    glBindVertexArray(shape);
    for (unsigned i = 0; i < head->parts; ++i) {
        const Part *p = &parts[i];
        if (p->kind != kind || p->mode != mode) continue;
        if (p->two_sided || shadow > 0.0f)
            glDisable(GL_CULL_FACE);
        else
            glEnable(GL_CULL_FACE);
        bind_picture(GL_TEXTURE2, p->sun_picture);
        bind_picture(GL_TEXTURE1, p->soft_picture);
        bind_picture(GL_TEXTURE0, p->colour_picture);
        if (lamps) glBindTexture(GL_TEXTURE_2D, lamps);
        glUniform4fv(uniform(program, "uColour"), 1, p->colour);
        glUniform1f(uniform(program, "uSlide"), p->slide < 0 ? 0.0f : slid(&slides[p->slide], tick));
        glDrawElements(GL_TRIANGLES, (GLsizei)p->index_count, GL_UNSIGNED_INT, (const void *)(4 * (size_t)p->first_index));
    }
    glDisable(GL_CULL_FACE);
}

static int is_seen(const float *camera, const Seat *seat)
{
    if (seat->place[0] < head->near_wall && draw_eye().x < head->near_wall) return 0;
    const float x = seat->place[0], y = seat->place[1] + 0.8f, z = seat->place[2], room = 4.0f;
    const float across = camera[0] * x + camera[4] * y + camera[8] * z + camera[12];
    const float up = camera[1] * x + camera[5] * y + camera[9] * z + camera[13];
    const float ahead = camera[3] * x + camera[7] * y + camera[11] * z + camera[15];
    return ahead > 0.0f && fabsf(across) < ahead + room && fabsf(up) < ahead + 2.0f * room;
}

static void find_seen_seats(const float *camera)
{
    unsigned count = 0;
    if (memcmp(seen_from, camera, sizeof seen_from) == 0) return;
    memcpy(seen_from, camera, sizeof seen_from);
    for (unsigned k = 0; k < head->kinds; ++k) {
        const unsigned first = count, end = kinds[k].first_seat + kinds[k].seat_count;
        for (unsigned i = kinds[k].first_seat; i < end; ++i)
            if (is_seen(camera, &seats[i])) seen[count++] = seats[i];
        seen_count[k] = count - first;
    }
    glBindBuffer(GL_ARRAY_BUFFER, seat_buffer);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(count * sizeof *seen), seen, GL_STREAM_DRAW);
}

static void draw_crowd(void)
{
    size_t first = 0;
    find_seen_seats(draw_camera());
    draw_use(crowd_program);
    glUniform1i(uniform(crowd_program, "uColourPicture"), 0);
    glBindVertexArray(crowd_shape);
    glBindBuffer(GL_ARRAY_BUFFER, seat_buffer);
    glEnable(GL_CULL_FACE);
    for (unsigned k = 0; k < head->kinds; ++k) {
        if (!seen_count[k]) continue;
        describe_seats(first);
        bind_picture(GL_TEXTURE0, kinds[k].picture);
        glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)kinds[k].index_count, GL_UNSIGNED_INT,
            (const void *)(4 * (size_t)kinds[k].first_index), (GLsizei)seen_count[k]);
        first += seen_count[k];
    }
    glDisable(GL_CULL_FACE);
}

// The lamps of a board: light on top of what is there.
static void draw_board(PartKind kind, GLuint picture)
{
    glBlendFunc(GL_ONE, GL_ONE);
    lamps = picture;
    draw_parts(lamp_program, kind, SEE_THROUGH, 0.0f);
    lamps = 0;
}

void stadium_draw(const StadiumLive *live)
{
    tick = live->tick;
    const int from_behind = draw_eye().x < -19.0f; // then the judges at that end would stand in the way
    draw_see_through(true);
    for (int mode = SOLID; mode <= SEE_THROUGH; ++mode) draw_parts(sky_program, SKY, (PartMode)mode, 0.0f);
    draw_see_through(false);
    for (int mode = SOLID; mode <= CUT_OUT; ++mode) {
        draw_parts(scene_program, SCENE, (PartMode)mode, 0.0f);
        draw_parts(scene_program, PEOPLE, (PartMode)mode, 0.0f);
        if (!from_behind) draw_parts(scene_program, PEOPLE_BEHIND, (PartMode)mode, 0.0f);
    }
    draw_crowd();
    // Lines, signs and wear lie on other surfaces; then glass.
    draw_see_through(true);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f);
    draw_parts(scene_program, SCENE, SEE_THROUGH, 0.0f);
    draw_board(SPEED_BOARD_LIGHT, live->speed_board);
    draw_board(SCORE_BOARD_LIGHT, live->score_board);
    glDisable(GL_POLYGON_OFFSET_FILL);
    draw_see_through(false);
    draw_begin_shadow();
    draw_parts(scene_program, PEOPLE, SOLID, 0.55f);
    if (!from_behind) draw_parts(scene_program, PEOPLE_BEHIND, SOLID, 0.55f);
    draw_end_shadow();
    glActiveTexture(GL_TEXTURE0);
}

void stadium_draw_net(void)
{
    draw_parts(scene_program, NET, SOLID, 0.0f);
    draw_see_through(true);
    draw_parts(scene_program, NET, CUT_OUT, 0.0f);
    draw_parts(scene_program, NET, SEE_THROUGH, 0.0f);
    draw_see_through(false);
    glActiveTexture(GL_TEXTURE0);
}
