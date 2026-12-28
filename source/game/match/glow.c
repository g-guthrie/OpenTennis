#include "glow.h"

#include "draw_tools.h"

#include <string.h>

enum { BETWEEN = 4, DOTS = 1 + (TAIL - 1) * BETWEEN }; // dots of the tail from one place to the next, and in all

static GLuint program, corners; // corners: none are given, the shader knows them

static const char *VERTEX = R"(
uniform vec4 uAt[53];    // where, and how large
uniform vec3 uRight, uUp;
out vec2 vOwn;
flat out float vFades;   // 0: the glow itself; then down the tail
void main() {
    vec2 corner = vec2(gl_VertexID & 1, gl_VertexID >> 1) * 2.0 - 1.0;
    vec4 at = uAt[gl_InstanceID];
    vOwn = corner;
    vFades = float(gl_InstanceID) / 53.0;
    gl_Position = uPicture * vec4(at.xyz + at.w * (corner.x * uRight + corner.y * uUp), 1.0);
}
)";

static const char *FRAGMENT = R"(
in vec2 vOwn;
flat in float vFades;
uniform vec3 uColour;
uniform float uPower;
out vec4 oColour;
void main() {
    const vec3 RED = vec3(1.0, 0.16, 0.08);
    float far = length(vOwn);
    if (far > 1.0) discard;
    if (vFades > 0.0) { // the tail
        oColour = vec4(RED, 0.22 * (1.0 - vFades) * (1.0 - far));
        return;
    }
    float glow = 0.85 * (1.0 - smoothstep(0.15, 0.72, far));
    float ring = uPower * 0.75 * (1.0 - smoothstep(0.0, 0.14, abs(far - 0.82)));
    oColour = vec4(mix(uColour, RED, ring / max(glow + ring, 0.001)), max(glow, ring));
}
)";

bool glow_open(void)
{
    program = draw_program(VERTEX, FRAGMENT);
    glGenVertexArrays(1, &corners);
    return program != 0;
}

void glow_begins(Glow *g, Kind kind, bool has_power)
{
    *g = (Glow){ .kind = kind == DROP_SHOT ? SLICE : kind, .has_power = has_power };
}

void glow_ends(Glow *g) { *g = (Glow){ 0 }; }

void glow_tick(Glow *g, Spot ball)
{
    memmove(g->been + 1, g->been, sizeof g->been - sizeof *g->been);
    g->been[0] = ball;
    if (g->count < TAIL) ++g->count;
}

static const float *colour_of(Kind kind)
{
    static const float GREEN[3] = { 0.20f, 1.0f, 0.35f }, BLUE[3] = { 0.20f, 0.55f, 1.0f }, YELLOW[3] = { 1.0f, 0.88f, 0.10f };
    return kind == TOPSPIN || kind == LOB ? BLUE : kind == SLICE ? YELLOW : GREEN;
}

// Small as it is, it has to be seen from the other end of the court too.
static float size_at(Spot at)
{
    const float LEAST = 0.15f, BY_DISTANCE = 0.0075f; // metres, and a share of how far off it is
    return at_least(LEAST, BY_DISTANCE * spot_apart(draw_eye(), at));
}

void glow_draw(const Glow *g)
{
    if (g->kind == NO_KIND || !g->count) return;
    float at[DOTS][4];
    const int dots = g->has_power ? 1 + (g->count - 1) * BETWEEN : 1;
    for (int i = 0; i < dots; ++i) {
        const int k = i / BETWEEN;
        const Spot p = i % BETWEEN ? spot_between(g->been[k], g->been[k + 1], (float)(i % BETWEEN) / BETWEEN) : g->been[k];
        const float size = size_at(p) * (i ? 0.6f * (1.0f - 0.7f * (float)i / DOTS) : 1.0f);
        memcpy(at[i], (float[4]){ p.x, p.y, p.z, size }, sizeof at[i]);
    }
    const Spot to_eye = spot_unit(spot_sub(draw_eye(), g->been[0])), right = spot_unit(spot_cross((Spot){ 0, 1, 0 }, to_eye)),
               up = spot_cross(to_eye, right);
    draw_use(program);
    glUniform4fv(glGetUniformLocation(program, "uAt"), dots, at[0]);
    glUniform3f(glGetUniformLocation(program, "uRight"), right.x, right.y, right.z);
    glUniform3f(glGetUniformLocation(program, "uUp"), up.x, up.y, up.z);
    glUniform3fv(glGetUniformLocation(program, "uColour"), 1, colour_of(g->kind));
    glUniform1f(glGetUniformLocation(program, "uPower"), g->has_power ? 1.0f : 0.0f);
    glBindVertexArray(corners);
    draw_see_through(true);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, dots);
    draw_see_through(false);
}
