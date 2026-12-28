// The programs the graphics card runs. Court space has z to the left, OpenGL wants z to the right: every program is given court
// space, and uPicture turns z over. All of them begin with HEAD.
// Those of a stadium are in stadium_shaders.h.
#ifndef GAME_SHADERS_H
#define GAME_SHADERS_H

static const char *HEAD = R"(#version 300 es
precision highp float;
uniform vec3 uSun, uOnPlayers, uOnStadium; // where the sun is, and its light
uniform mat4 uPicture;
uniform vec3 uEye;

// Light from the sun, the sky and the court. n and v point away from the surface.
vec3 light(vec3 base, vec3 n, vec3 v, float gloss) {
    vec3 h = normalize(uSun + v);
    vec3 sky = mix(vec3(0.20, 0.22, 0.25), vec3(0.42, 0.50, 0.62), 0.5 + 0.5 * n.y);
    float shine = gloss * pow(max(dot(n, h), 0.0), 40.0) * step(0.0, dot(n, uSun));
    return base * (sky + uOnPlayers * max(dot(n, uSun), 0.0)) + vec3(shine);
}

// A stadium's own pictures say how much light from around reaches a spot, and whether the sun does.
vec3 stadium_light(vec3 n, vec3 soft, float sun) {
    return soft * vec3(0.70, 0.73, 0.78) + sun * uOnStadium * max(dot(n, uSun), 0.0);
}

vec3 shown(vec3 c) {
    c = c / (1.0 + 0.25 * c);
    return pow(c, vec3(1.0 / 2.2));
}

// The shape laid flat on the court, away from the sun.
vec3 shadow_of(vec3 place) {
    place -= uSun * (max(place.y, 0.0) / uSun.y);
    return vec3(place.x, 0.004, place.z);
}

const vec3 SHADOW = vec3(0.02, 0.03, 0.06);
)";

// ---- the players ----

static const char *SKIN_VERTEX = R"(
layout(location = 0) in vec3 aPlace;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;
layout(location = 3) in uvec4 aBones;
layout(location = 4) in vec4 aWeights;
uniform vec4 uBones[3 * 72];
uniform vec4 uStand; // where the player stands and cos, sin of where they look
uniform float uShadow;
out vec3 vPlace;
out vec3 vNormal;
out vec2 vUv;
void main() {
    vec4 a = vec4(0.0), b = a, c = a;
    for (int i = 0; i < 4; ++i) {
        int k = 3 * int(aBones[i]);
        a += aWeights[i] * uBones[k];
        b += aWeights[i] * uBones[k + 1];
        c += aWeights[i] * uBones[k + 2];
    }
    vec4 p = vec4(0.01 * aPlace, 1.0);
    vec3 q = 0.01 * vec3(dot(a, p), dot(b, p), dot(c, p));
    vec3 n = vec3(dot(a.xyz, aNormal), dot(b.xyz, aNormal), dot(c.xyz, aNormal));
    vPlace = vec3(uStand.x + uStand.z * q.x + uStand.w * q.z, q.y, uStand.y + uStand.z * q.z - uStand.w * q.x);
    vNormal = vec3(uStand.z * n.x + uStand.w * n.z, n.y, uStand.z * n.z - uStand.w * n.x);
    if (uShadow > 0.0) vPlace = shadow_of(vPlace);
    vUv = aUv;
    gl_Position = uPicture * vec4(vPlace, 1.0);
}
)";

static const char *SKIN_FRAGMENT = R"(
in vec3 vPlace;
in vec3 vNormal;
in vec2 vUv;
uniform sampler2D uColourPicture, uNormalPicture;
uniform vec4 uColour;
uniform int uHasNormals, uCutOut;
uniform float uShadow, uGloss;
out vec4 oColour;
void main() {
    vec4 base = texture(uColourPicture, vUv) * uColour;
    if (uCutOut == 1 && base.a < 0.45) discard;
    if (uShadow > 0.0) {
        oColour = vec4(SHADOW, uShadow * (uCutOut == 2 ? base.a : 1.0));
        return;
    }
    vec3 v = normalize(uEye - vPlace), n = normalize(vNormal);
    if (dot(n, v) < -0.2) n = -n;
    if (uHasNormals == 1) {
        // No tangents in the files: the picture's own directions follow from how it lies on the screen.
        vec3 dx = dFdx(vPlace), dy = dFdy(vPlace);
        vec2 ux = dFdx(vUv), uy = dFdy(vUv);
        vec3 up = cross(dy, n), across = cross(n, dx);
        vec3 t = up * ux.x + across * uy.x, b = up * ux.y + across * uy.y;
        float big = max(dot(t, t), dot(b, b));
        vec3 m = texture(uNormalPicture, vUv).xyz * 2.0 - 1.0;
        float turned = dot(cross(dx, dy), n) < 0.0 ? -1.0 : 1.0;
        if (big > 0.0) n = normalize((t * m.x - b * m.y) * turned * inversesqrt(big) + n * max(m.z, 0.2));
    }
    oColour = vec4(shown(light(base.rgb, n, v, uGloss)), uCutOut == 2 ? base.a : 1.0);
}
)";

// ---- the ball ----

static const char *BALL_VERTEX = R"(
layout(location = 0) in vec3 aPlace;
uniform vec4 uMove; // added, and a size
uniform float uShadow;
out vec3 vPlace;
out vec3 vOwn;
void main() {
    vOwn = aPlace;
    vPlace = uMove.xyz + uMove.w * aPlace;
    if (uShadow > 0.0) vPlace = shadow_of(vPlace);
    gl_Position = uPicture * vec4(vPlace, 1.0);
}
)";

static const char *BALL_FRAGMENT = R"(
in vec3 vPlace;
in vec3 vOwn;
uniform float uShadow;
out vec4 oColour;
void main() {
    if (uShadow > 0.0) {
        oColour = vec4(SHADOW, uShadow);
        return;
    }
    vec3 n = normalize(vOwn);
    oColour = vec4(shown(light(vec3(0.62, 0.80, 0.09), n, normalize(uEye - vPlace), 0.0)), 1.0);
}
)";

// ---- the display ----

static const char *SCREEN_VERTEX = R"(
layout(location = 0) in vec2 aPlace;
layout(location = 1) in vec2 aPicture;
layout(location = 2) in vec4 aColor;
uniform vec2 uHalf;
out vec2 vPicture;
out vec4 vColor;
void main() {
    vPicture = aPicture;
    vColor = aColor;
    gl_Position = vec4(aPlace / uHalf, 0.0, 1.0);
}
)";

static const char *SCREEN_FRAGMENT = R"(
uniform sampler2D uSheet;
in vec2 vPicture;
in vec4 vColor;
out vec4 oColor;
void main() {
    oColor = clamp(vColor, 0.0, 1.0) * texture(uSheet, vPicture);
}
)";

typedef enum Shader { SKIN, BALL, SCREEN, SHADERS } Shader;

#endif
