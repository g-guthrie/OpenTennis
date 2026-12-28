#include "draw.h"
#include "draw_tools.h"
#include "shaders.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct DrawnModel {
    const Model *model;
    GLuint shape, buffer[2]; // buffer: its corners, and which three make a triangle
    GLuint *pictures;
};

static GLuint programs[SHADERS], ball_shape, white, screen_shape, screen_points, screen_picture;
static int ball_indices;
static float picture[16];
static Spot eye;
static Daylight daylight = { { -0.703f, 0.578f, 0.415f }, { 1.34f, 1.29f, 1.18f }, { 1.70f, 1.60f, 1.42f } };

static GLuint compile(GLenum kind, const char *text)
{
    const char *parts[2] = { HEAD, text };
    GLuint shader = glCreateShader(kind);
    GLint fine;
    glShaderSource(shader, 2, parts, NULL);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &fine);
    if (!fine) {
        char why[1000];
        glGetShaderInfoLog(shader, sizeof why, NULL, why);
        fprintf(stderr, "shader: %s\n", why);
        return 0;
    }
    return shader;
}

GLuint draw_program(const char *vertex, const char *fragment)
{
    GLuint v = compile(GL_VERTEX_SHADER, vertex), f = compile(GL_FRAGMENT_SHADER, fragment), p = glCreateProgram();
    GLint fine;
    if (!v || !f) return 0;
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    glGetProgramiv(p, GL_LINK_STATUS, &fine);
    return fine ? p : 0;
}

static GLint uniform(Shader s, const char *name) { return glGetUniformLocation(programs[s], name); }

static void make_ball(void)
{
    enum { ROUND = 20, UP = 12 };

    float points[(ROUND + 1) * (UP + 1)][3];
    unsigned short indices[ROUND * UP * 6];
    int n = 0;
    for (int i = 0; i <= UP; ++i)
        for (int k = 0; k <= ROUND; ++k) {
            const float a = HALF_TURN * (float)i / UP, b = 2.0f * HALF_TURN * (float)k / ROUND;
            float *p = points[i * (ROUND + 1) + k];
            p[0] = sinf(a) * cosf(b);
            p[1] = cosf(a);
            p[2] = sinf(a) * sinf(b);
        }
    for (int i = 0; i < UP; ++i)
        for (int k = 0; k < ROUND; ++k) {
            unsigned short a = (unsigned short)(i * (ROUND + 1) + k), b = (unsigned short)(a + ROUND + 1);
            unsigned short six[6] = { a, b, (unsigned short)(a + 1), (unsigned short)(a + 1), b, (unsigned short)(b + 1) };
            memcpy(indices + n, six, sizeof six);
            n += 6;
        }
    ball_indices = n;
    GLuint buffer[2];
    glGenVertexArrays(1, &ball_shape);
    glBindVertexArray(ball_shape);
    glGenBuffers(2, buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer[0]);
    glBufferData(GL_ARRAY_BUFFER, sizeof points, points, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffer[1]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof indices, indices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, NULL);
}

bool draw_open(void)
{
    static const unsigned char WHITE[4] = { 255, 255, 255, 255 };
    programs[SKIN] = draw_program(SKIN_VERTEX, SKIN_FRAGMENT);
    programs[BALL] = draw_program(BALL_VERTEX, BALL_FRAGMENT);
    programs[SCREEN] = draw_program(SCREEN_VERTEX, SCREEN_FRAGMENT);
    for (int i = 0; i < SHADERS; ++i)
        if (!programs[i]) return false;
    make_ball();
    glGenTextures(1, &white);
    glBindTexture(GL_TEXTURE_2D, white);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, WHITE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    return true;
}

GLuint draw_picture(const unsigned char *bytes, size_t size, bool is_colour)
{
    static const unsigned char GREY[4] = { 128, 128, 128, 255 };
    GLuint texture;
    if (!bytes) return white;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, is_colour ? GL_SRGB8_ALPHA8 : GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, GREY);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, 0x84FE /* anisotropy, where there is any */, 8.0f);
    while (glGetError() != GL_NO_ERROR) {}
    picture_unpacks(texture, bytes, size, is_colour);
    return texture;
}

DrawnModel *draw_load(const Model *model)
{
    DrawnModel *d = calloc(1, sizeof *d);
    unsigned char *is_colour = calloc((size_t)model->picture_count + 1, 1);
    if (!d || !is_colour) return free(d), free(is_colour), NULL;
    d->model = model;
    d->pictures = calloc((size_t)model->picture_count + 1, sizeof *d->pictures);
    for (int i = 0; i < model->part_count; ++i)
        if (model->parts[i].colour_picture >= 0) is_colour[model->parts[i].colour_picture] = 1;
    for (int i = 0; d->pictures && i < model->picture_count; ++i)
        d->pictures[i] = draw_picture(model->picture_bytes + model->pictures[i].offset, model->pictures[i].size, is_colour[i]);
    free(is_colour);
    glGenVertexArrays(1, &d->shape);
    glBindVertexArray(d->shape);
    glGenBuffers(2, d->buffer);
    glBindBuffer(GL_ARRAY_BUFFER, d->buffer[0]);
    glBufferData(
        GL_ARRAY_BUFFER, (GLsizeiptr)model->vertex_count * (GLsizeiptr)sizeof(ModelVertex), model->vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, d->buffer[1]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, 4 * (GLsizeiptr)model->index_count, model->indices, GL_STATIC_DRAW);
    for (GLuint i = 0; i < 5; ++i) glEnableVertexAttribArray(i);
    glVertexAttribPointer(0, 3, GL_SHORT, GL_FALSE, sizeof(ModelVertex), (void *)offsetof(ModelVertex, position));
    glVertexAttribPointer(1, 3, GL_BYTE, GL_TRUE, sizeof(ModelVertex), (void *)offsetof(ModelVertex, normal));
    glVertexAttribPointer(2, 2, GL_HALF_FLOAT, GL_FALSE, sizeof(ModelVertex), (void *)offsetof(ModelVertex, uv));
    glVertexAttribIPointer(3, 4, GL_UNSIGNED_BYTE, sizeof(ModelVertex), (void *)offsetof(ModelVertex, bones));
    glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(ModelVertex), (void *)offsetof(ModelVertex, weights));
    return d;
}

void draw_use(GLuint program)
{
    glUseProgram(program);
    glUniformMatrix4fv(glGetUniformLocation(program, "uPicture"), 1, GL_FALSE, picture);
    glUniform3f(glGetUniformLocation(program, "uEye"), eye.x, eye.y, eye.z);
    glUniform3fv(glGetUniformLocation(program, "uSun"), 1, daylight.sun);
    glUniform3fv(glGetUniformLocation(program, "uOnPlayers"), 1, daylight.on_players);
    glUniform3fv(glGetUniformLocation(program, "uOnStadium"), 1, daylight.on_stadium);
}

static void use(Shader s) { draw_use(programs[s]); }

void draw_daylight(const Daylight *d) { daylight = *d; }

const float *draw_camera(void) { return picture; }

Spot draw_eye(void) { return eye; }

void draw_begin(const Camera *camera, int width, int height)
{
    const float near = 0.5f, far = 3500.0f, deep = (far + near) / (far - near);
    const float tall = 1.0f / tanf(0.5f * camera->height_angle), wide = tall * (float)height / (float)width;
    // The usual view, worked out with z turned over: `right` is towards -z for someone who looks along +x.
    const Spot forward = spot_unit(spot_sub(camera->target, camera->eye));
    const Spot right = spot_unit(spot_cross((Spot){ 0, 1, 0 }, forward)), up = spot_cross(forward, right);
    eye = camera->eye;
    const float rows[3][4] = { { right.x, right.y, right.z, -spot_dot(right, eye) }, { up.x, up.y, up.z, -spot_dot(up, eye) },
        { forward.x, forward.y, forward.z, -spot_dot(forward, eye) } };
    for (int k = 0; k < 4; ++k) {
        picture[4 * k] = wide * rows[0][k];
        picture[4 * k + 1] = tall * rows[1][k];
        picture[4 * k + 2] = deep * rows[2][k] - (k == 3 ? 2.0f * far * near / (far - near) : 0.0f);
        picture[4 * k + 3] = rows[2][k];
    }
    glViewport(0, 0, width, height);
    glClearColor(0.42f, 0.55f, 0.70f, 1.0f);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
}

void draw_see_through(bool yes)
{
    if (yes)
        glEnable(GL_BLEND);
    else
        glDisable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(!yes);
}

void draw_begin_shadow(void)
{
    draw_see_through(true);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_EQUAL, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
}

void draw_end_shadow(void)
{
    glDisable(GL_STENCIL_TEST);
    draw_see_through(false);
}

void draw_unload(DrawnModel *d)
{
    if (!d) return;
    for (int i = 0; i < d->model->picture_count; ++i)
        if (d->pictures[i] != white) glDeleteTextures(1, &d->pictures[i]);
    glDeleteBuffers(2, d->buffer);
    glDeleteVertexArrays(1, &d->shape);
    free(d->pictures);
    free(d);
}

typedef enum Pass { PASS_SHADOW, PASS_SOLID, PASS_SEE_THROUGH, PASSES } Pass;

static void bind_picture(GLenum unit, const DrawnModel *d, int which)
{
    glActiveTexture(unit);
    glBindTexture(GL_TEXTURE_2D, which < 0 ? white : d->pictures[which]);
}

static void draw_part(const DrawnModel *d, const ModelPart *p)
{
    bind_picture(GL_TEXTURE1, d, p->normal_picture);
    bind_picture(GL_TEXTURE0, d, p->colour_picture);
    glUniform1i(uniform(SKIN, "uHasNormals"), p->normal_picture >= 0);
    glUniform1i(uniform(SKIN, "uCutOut"), (int)p->mode);
    glUniform1f(uniform(SKIN, "uGloss"), p->in_bone_space ? 0.35f : 0.05f);
    glUniform4fv(uniform(SKIN, "uColour"), 1, p->colour);
    glDrawElements(GL_TRIANGLES, (GLsizei)p->index_count, GL_UNSIGNED_INT, (void *)(4 * (size_t)p->first_index));
}

void draw_player(const DrawnModel *d, const Bone *bones, Spot place, float facing)
{
    const float SHADOW = 0.55f;
    const Model *m = d->model;
    Matrix34 skin[MODEL_MOST_BONES], bone[MODEL_MOST_BONES]; // skin: also undoes the pose the model was made in
    for (int i = 0; i < m->bone_count; ++i) {
        bone[i] = matrix_of_bone(&bones[i]);
        skin[i] = matrix_multiply(&bone[i], &m->undo_rest[i]);
    }
    use(SKIN);
    glUniform4f(uniform(SKIN, "uStand"), place.x, place.z, cosf(facing), sinf(facing));
    glUniform1i(uniform(SKIN, "uColourPicture"), 0);
    glUniform1i(uniform(SKIN, "uNormalPicture"), 1);
    glBindVertexArray(d->shape);
    for (Pass pass = 0; pass < PASSES; ++pass) {
        const Matrix34 *given = NULL;
        glUniform1f(uniform(SKIN, "uShadow"), pass == PASS_SHADOW ? SHADOW : 0.0f);
        if (pass == PASS_SHADOW) draw_begin_shadow();
        if (pass == PASS_SEE_THROUGH) draw_see_through(true);
        for (int i = 0; i < m->part_count; ++i) {
            const ModelPart *p = &m->parts[i];
            if (pass != PASS_SHADOW && (p->mode == PART_SEE_THROUGH) != (pass == PASS_SEE_THROUGH)) continue;
            const Matrix34 *wanted = p->in_bone_space ? bone : skin;
            if (given != wanted) glUniform4fv(uniform(SKIN, "uBones"), 3 * m->bone_count, wanted[0].m);
            given = wanted;
            draw_part(d, p);
        }
        if (pass == PASS_SHADOW) draw_end_shadow();
        if (pass == PASS_SEE_THROUGH) draw_see_through(false);
    }
}

void draw_ball(Spot centre, float radius)
{
    use(BALL);
    glUniform4f(uniform(BALL, "uMove"), centre.x, centre.y, centre.z, radius);
    glBindVertexArray(ball_shape);
    for (int shadow = 1; shadow >= 0; --shadow) {
        glUniform1f(uniform(BALL, "uShadow"), shadow ? 0.6f : 0.0f);
        if (shadow) draw_begin_shadow();
        glDrawElements(GL_TRIANGLES, ball_indices, GL_UNSIGNED_SHORT, NULL);
        if (shadow) draw_end_shadow();
    }
}

void draw_screen_picture(const unsigned char *png, size_t size)
{
    static const int SIZES[3] = { 2, 2, 4 };
    size_t at = 0;
    screen_picture = draw_picture(png, size, 0);
    glGenVertexArrays(1, &screen_shape);
    glBindVertexArray(screen_shape);
    glGenBuffers(1, &screen_points);
    glBindBuffer(GL_ARRAY_BUFFER, screen_points);
    for (GLuint i = 0; i < 3; ++i) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, SIZES[i], GL_FLOAT, GL_FALSE, sizeof(ScreenPoint), (const void *)at);
        at += 4 * (size_t)SIZES[i];
    }
}

void draw_screen(const ScreenPoint *points, int count, float half_wide, float half_tall)
{
    glUseProgram(programs[SCREEN]);
    glUniform2f(uniform(SCREEN, "uHalf"), half_wide, half_tall);
    glUniform1i(uniform(SCREEN, "uSheet"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, screen_picture);
    glBindVertexArray(screen_shape);
    glBindBuffer(GL_ARRAY_BUFFER, screen_points);
    glBufferData(GL_ARRAY_BUFFER, count * (GLsizeiptr)sizeof *points, points, GL_STREAM_DRAW);
    glDisable(GL_DEPTH_TEST);
    draw_see_through(true);
    glDrawArrays(GL_TRIANGLES, 0, count);
    draw_see_through(false);
}
