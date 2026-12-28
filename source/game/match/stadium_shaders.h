// What the graphics card runs for a stadium, its crowd and its sky. HEAD of shaders.h comes before each.
#ifndef GAME_STADIUM_SHADERS_H
#define GAME_STADIUM_SHADERS_H

static const char *SCENE_VERTEX = R"(
layout(location = 0) in vec3 aPlace;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;
layout(location = 3) in vec2 aLightUv;
layout(location = 4) in vec4 aColour;
uniform float uShadow, uSlide;
out vec3 vPlace;
out vec3 vNormal;
out vec2 vUv;
out vec2 vLightUv;
out vec4 vColour;
void main() {
    vPlace = aPlace;
    vNormal = aNormal;
    vUv = aUv + vec2(uSlide, 0.0);
    vLightUv = aLightUv;
    vColour = aColour;
    if (uShadow > 0.0) vPlace = shadow_of(vPlace);
    gl_Position = uPicture * vec4(vPlace, 1.0);
}
)";

static const char *SCENE_FRAGMENT = R"(
in vec3 vPlace;
in vec3 vNormal;
in vec2 vUv;
in vec2 vLightUv;
in vec4 vColour;
uniform sampler2D uColourPicture, uSoftPicture, uSunPicture;
uniform vec4 uColour;
uniform float uShadow, uCutOut, uSeenFrom;
out vec4 oColour;
void main() {
    vec4 base = texture(uColourPicture, vUv) * uColour * vColour;
    if (base.a < uCutOut || vPlace.x < uSeenFrom) discard;
    if (uShadow > 0.0) {
        oColour = vec4(SHADOW, uShadow);
        return;
    }
    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing) n = -n;
    vec3 soft = texture(uSoftPicture, vLightUv).rgb;
    float sun = texture(uSunPicture, vLightUv).r;
    oColour = vec4(shown(base.rgb * stadium_light(n, soft, sun)), base.a);
}
)";

static const char *CROWD_VERTEX = R"(
layout(location = 0) in vec3 aPlace;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;
layout(location = 5) in vec4 aSeat; // where, and which way they face
layout(location = 6) in vec2 aSize;
layout(location = 7) in vec4 aLook; // which of four people, sun
layout(location = 8) in vec4 aSoft;
out vec3 vNormal;
out vec2 vUv;
flat out vec4 vLight;
void main() {
    float c = cos(aSeat.w), s = sin(aSeat.w);
    vec3 p = aPlace * vec3(1.0, aSize);
    vNormal = vec3(c * aNormal.x + s * aNormal.z, aNormal.y, c * aNormal.z - s * aNormal.x);
    vUv = aUv + 0.5 * step(0.25, aLook.xy);
    vLight = vec4(aSoft.rgb, aLook.z);
    gl_Position = uPicture * vec4(aSeat.xyz + vec3(c * p.x + s * p.z, p.y, c * p.z - s * p.x), 1.0);
}
)";

static const char *CROWD_FRAGMENT = R"(
in vec3 vNormal;
in vec2 vUv;
flat in vec4 vLight;
uniform sampler2D uColourPicture;
out vec4 oColour;
void main() {
    vec3 n = normalize(vNormal);
    oColour = vec4(shown(texture(uColourPicture, vUv).rgb * stadium_light(n, vLight.rgb, vLight.w)), 1.0);
}
)";

static const char *LAMP_FRAGMENT = R"(
in vec2 vUv;
uniform sampler2D uColourPicture;
out vec4 oColour;
void main() {
    oColour = texture(uColourPicture, vUv);
}
)";

static const char *SKY_FRAGMENT = R"(
in vec2 vUv;
in vec4 vColour;
uniform sampler2D uColourPicture;
uniform vec4 uColour;
out vec4 oColour;
void main() {
    vec4 c = texture(uColourPicture, vUv) * uColour * vColour;
    oColour = vec4(pow(c.rgb, vec3(1.0 / 2.2)), c.a);
}
)";

#endif
