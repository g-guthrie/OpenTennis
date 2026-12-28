// The four styles of the computer's players: what each likes to do, and how much. Change a number and he plays differently.
#include "computer.h"
#include "../names.h"

static const Style DEFENDER = {
    .name = LOST_BASELINE_DEFENDER,
    .shots = {
        { &DEFENDER_RALLY, 0.4f },
        { &OPEN_COURT, 0.3f },
        { &DEFENDER_ATTACK, 0.2f },
        { &WRONG_FOOT, 0.2f },
        { &DEFENDER_SLICE, 0.15f },
        { &DEFENDER_DEFEND, 0.1f },
        { &PASS, 0.0f },
        { &HIGH_LOB, -0.1f },
        { &DROP, -0.1f },
    },
    .returns = { { &DEEP_RETURN, 1.0f }, { &SHORT_RETURN, 1.0f } },
    .serves = { { &SERVE_BY_BUTTON, 0.7f }, { &SERVE_BY_STICK, 0.5f } },
    .waits = defender_waits,
    .reacts_after = 10,
};

static const Style ATTACKER = {
    .name = NAME_AI_STYLE_BASELINE_ATTACKER,
    .shots = {
        { &ATTACKER_ATTACK, 0.25f },
        { &ATTACKER_TO_CORNERS, 0.25f },
        { &RALLY, 0.2f },
        { &OPEN_COURT, 0.2f },
        { &WRONG_FOOT, 0.1f },
        { &DEFEND, 0.1f },
        { &PASS, 0.0f },
        { &HIGH_LOB, -0.1f },
        { &DROP, -0.1f },
    },
    .returns = { { &DEEP_RETURN, 1.0f }, { &SHORT_RETURN, 1.0f } },
    .serves = { { &SERVE_BY_BUTTON, 0.7f }, { &SERVE_BY_STICK, 0.5f } },
    .waits = attacker_waits,
    .reacts_after = 9,
    .comes_in_from = 1000,
};

static const Style SERVE_AND_VOLLEYER = {
    .name = NAME_AI_STYLE_SERVE_AND_VOLLEY,
    .shots = {
        { &RALLY, 0.4f },
        { &OPEN_COURT, 0.3f },
        { &ATTACK, 0.2f },
        { &TO_CORNERS, 0.1f },
        { &DEFEND, 0.0f },
        { &PASS, 0.0f },
        { &HIGH_LOB, -0.1f },
        { &DROP, -0.1f },
    },
    .returns = { { &DEEP_RETURN, 1.0f }, { &SHORT_RETURN, 1.0f } },
    .serves = { { &SERVE_AND_COME_IN, 0.6f }, { &SERVE_BY_STICK, 0.2f } },
    .waits = serve_and_volley_waits,
    .reacts_after = 10,
    .comes_in_from = 1400,
};

static const Style ALL_ROUNDER = {
    .name = NAME_AI_STYLE_ALL_ROUNDER,
    .shots = {
        { &ATTACK, 0.3f },
        { &WRONG_FOOT, 0.2f },
        { &ALL_ROUNDER_SLICE, 0.1f },
        { &OPEN_COURT, 0.1f },
        { &RALLY, 0.1f },
        { &TO_CORNERS, 0.1f },
        { &DEFEND, 0.0f },
        { &PASS, 0.0f },
        { &HIGH_LOB, -0.1f },
        { &DROP, -0.1f },
    },
    .returns = { { &DEEP_RETURN, 1.0f }, { &SHORT_RETURN, 0.5f } },
    .serves = { { &SERVE_BY_BUTTON, 0.6f }, { &SERVE_BY_STICK, 0.5f }, { &SPIN_SERVE_AND_COME_IN, 0.2f } },
    .waits = all_rounder_waits,
    .reacts_after = 10,
    .comes_in_from = 1000,
    .follows_drop_shots = true,
};

const Style *find_style(uint32_t name)
{
    static const Style *const ALL[] = { &DEFENDER, &ATTACKER, &SERVE_AND_VOLLEYER, &ALL_ROUNDER };
    for (int i = 0; i < 4; ++i)
        if (ALL[i]->name == name) return ALL[i];
    return ALL[0];
}
