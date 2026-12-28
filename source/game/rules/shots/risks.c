// The shots that risk all.
// Each function reads the records in Among and fills in its part of the shot. The numbers are the original's; change them as you like.
#include "shots.h"

// ---- aim ----

static const Ease SPIN_AIM_EASE = {
    .height = CURVE(0,-0.4, 40,-0.3, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.4, -0.1 }, .half_volley = { -0.4, -0.2, -0.4, -0.2 },
    .tired = CURVE(0,-0.1, 0.2,0), .low_slice = CURVE(0,-0.3, 60,-0.2, 100,-0.1, 120,0),
};
static const ByEase SPIN_AIM_TIMING = {
    .hard = CURVE(-1,0.2, -0.2,0.4, -0.05,0.8, 0,1, 0.05,0.8, 0.2,0.4, 1,0),
    .nearly_usual = CURVE(-1,0.7, -0.2,0.8, -0.1,0.8, 0,1, 0.2,0.6, 1,0.2),
    .usual = CURVE(-1,0.7, -0.2,0.8, -0.1,0.8, 0,1, 0.2,0.6, 1,0.4),
    .easy = CURVE(-1,0.8, -0.2,0.9, -0.05,1, 0.05,1, 0.2,0.8, 1,0.6),
};
static const Ease FLAT_AIM_EASE = {
    .height = CURVE(0,-0.2, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.4, -0.1 }, .half_volley = { -0.4, -0.2, -0.4, -0.2 },
    .tired = CURVE(0,-0.1, 0.2,0), .low_slice = CURVE(0,-0.3, 60,-0.2, 100,-0.1, 120,0),
};
static const ByEase FLAT_AIM_TIMING = {
    .hard = CURVE(-1,0.2, -0.2,0.4, -0.05,0.8, 0,1, 0.05,0.8, 0.2,0.4, 1,0),
    .nearly_usual = CURVE(-1,0.7, -0.2,0.8, -0.1,0.8, 0,1, 0.2,0.6, 1,0.2),
    .usual = CURVE(-1,0.7, -0.2,0.8, -0.1,0.8, 0,1, 0.1,0.8, 0.2,0.7, 1,0.6),
    .easy = CURVE(-1,0.8, -0.2,0.9, -0.05,1, 0.05,1, 0.2,0.8, 1,0.7),
};

static void aims(const Among *a, ShotMade *made, float quality)
{
    const State *me = a->player;
    quality = as_share(quality);
    made->grade = in_steps(quality, USUAL_STEPS);
    made->falls_short = mix(
        curve(me->aim.spread, 0,400, 0.5,300, 0.5,200, 1,0),
        curve(me->aim.spread, 0,100, 1,0),
        curve(quality, 0,0, 0.5,0.2, 1,1));
}

static float spin_quality(const Among *a)
{
    const State *me = a->player;
    const float sum = ease_of_ball(a, &SPIN_AIM_EASE) + late_and_low(a, &SPIN_AIM_EASE.low_slice);
    const float ease = mix(curve(sum, 0,0, 0.5,0.4, 0.8,0.7, 1,1), as_share(sum), me->meets.skill);
    return well_timed(a, ease, &SPIN_AIM_TIMING)
        + passing_shot_finesse(a)
        + curve(me->meets.is_planted, 0,0, 1,0.1)
        + (me->meets.is_crossing * (a->skill[HAS_INSIDE_OUT_MASTER] * 0.2f));
}

void aim_topspin_risk(const Among *a, ShotMade *made)
{
    aims(a, made, spin_quality(a) + (curve(a->player->match.topspins, 0,0, 10,0.5) * a->skill[HAS_TOPSPIN_INVASION]));
}

void aim_slice_risk(const Among *a, ShotMade *made)
{
    aims(a, made, spin_quality(a) + (curve(a->player->match.slices, 0,0, 10,0.5) * a->skill[HAS_SLICE_INVASION]));
}

void aim_flat_risk(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float planted = mix(curve(me->meets.is_planted, 0,0, 1,0.05), curve(me->meets.is_planted, 0,0, 1,0.1), me->meets.skill);
    aims(a, made, well_timed(a, ease_to_play(a, &FLAT_AIM_EASE), &FLAT_AIM_TIMING)
        + passing_shot_finesse(a)
        + planted
        + (me->meets.is_crossing * (a->skill[HAS_INSIDE_OUT_MASTER] * 0.2f)));
}

// ---- faults ----

static const Ease TOPSPIN_FAULTS_EASE = {
    .height = CURVE(0,-0.2, 50,-0.1, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.5, -0.3, -0.5, -0.3 },
    .tired = CURVE(0,-0.4, 0.2,-0.1, 1,0),
};
static const Ease SLICE_FAULTS_EASE = {
    .height = CURVE(0,-0.2, 100,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.5, -0.3, -0.5, -0.3 },
    .tired = CURVE(0,-0.4, 0.2,-0.1, 1,0),
};
static const Ease FLAT_FAULTS_EASE = {
    .height = CURVE(0,-0.4, 50,-0.2, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.4, -0.2, -0.4, -0.2 },
    .tired = CURVE(0,-0.4, 0.4,0),
};
static const BySkill SPIN_FAULTS_TIMING = {
    .hard = CURVE(-0.4,0.8, 0,0, 0.4,1),
    .easy = CURVE(-0.4,0.8, -0.1,0, 0.1,0, 0.4,1),
    .hard_skilled = CURVE(-0.4,0.6, 0,0, 0.4,0.8),
    .easy_skilled = CURVE(-0.4,0.6, -0.2,0, 0.2,0, 0.4,0.8),
};
static const BySkill FLAT_FAULTS_TIMING = {
    .hard = CURVE(-0.2,0.8, 0,0, 0.2,1),
    .easy = CURVE(-0.2,0.8, -0.1,0, 0.1,0, 0.2,1),
    .hard_skilled = CURVE(-0.2,0.6, 0,0, 0.2,0.8),
    .easy_skilled = CURVE(-0.2,0.6, -0.1,0, 0.1,0, 0.2,0.8),
};

// passing: the talent for passing shots helps to keep it in.
static void errs(const Among *a, ShotMade *made, float mistake, bool passing)
{
    const float error = error_between(a, mistake * steadier(a, &MUCH_STEADIER));
    made->beyond = along(&BEYOND_SOON, error);
    made->out_chance = passing ? mix(error, curve(error, 0.2,0, 1,0.8), a->skill[HAS_PASSING_SHOT_SNIPER]) : error;
}

void faults_topspin_risk(const Among *a, ShotMade *made)
{
    errs(a, made, mistimed(a, ease_to_keep_in(a, &TOPSPIN_FAULTS_EASE), &SPIN_FAULTS_TIMING, charge_costs(a)), true);
}

void faults_slice_risk(const Among *a, ShotMade *made)
{
    errs(a, made, mistimed(a, ease_to_keep_in(a, &SLICE_FAULTS_EASE), &SPIN_FAULTS_TIMING, charge_costs(a)), false);
}

void faults_flat_risk(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float full_charge = mix(curve(me->press.held, 0.9,0, 1,-0.2), curve(me->press.held, 0.9,0, 1,-0.1), me->meets.skill);
    const float ease = as_share(ease_of_ball(a, &FLAT_FAULTS_EASE) + full_charge);
    errs(a, made, mistimed(a, ease, &FLAT_FAULTS_TIMING, me->meets.skill), true);
}

// ---- power ----

static const Ease TOPSPIN_POWER_EASE = {
    .height = CURVE(0,-0.4, 40,-0.4, 40,-0.3, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .late_only = true, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.5, -0.3, -0.5, -0.3 },
    .tired = CURVE(0,-0.1, 0.2,0),
};
static const Ease SLICE_POWER_EASE = {
    .height = CURVE(0,-0.4, 40,-0.3, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .late_only = true, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.5, -0.3, -0.5, -0.3 },
    .tired = CURVE(0,-0.1, 0.2,0),
};
static const Ease FLAT_POWER_EASE = {
    .height = CURVE(0,-0.5, 50,-0.3, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .late_only = true, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.5, -0.3, -0.5, -0.3 },
    .tired = CURVE(0,-0.2, 0.4,0),
};
static const ByEase SLICE_POWER_TIMING = {
    .hard = CURVE(-1,0.3, -0.6,0.4, -0.2,0.6, -0.05,0.8, 0,0.9, 0.05,0.7, 0.2,0.5, 1,0),
    .nearly_usual = CURVE(-1,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.2),
    .usual = CURVE(-1,0.8, -0.2,0.9, 0,1, 1,0.5),
    .easy = CURVE(-1,0.7, -0.2,0.8, 0,1, 0.2,0.8, 1,0.6),
};
static const ByEase FLAT_POWER_TIMING = {
    .hard = CURVE(-1,0.3, -0.6,0.4, -0.2,0.6, -0.05,0.8, 0,0.9, 0.05,0.7, 0.2,0.5, 1,0),
    .usual = CURVE(-1,0.5, -0.6,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.2),
    .easy = CURVE(-1,0.7, -0.2,0.9, 0,1, 0.2,0.9, 1,0.6),
};
static const Counter COUNTER_FLAT = {
    .timing = CURVE(-1,0, -0.1,0.2, 0,1, 0.1,0.2, 1,0),
    .timing_skilled = CURVE(-1,0, -0.3,0.3, -0.1,0.5, 0,1, 0.1,0.5, 0.3,0.3, 1,0),
    .pace_lost = CURVE(40,0.8, 60,0.9),
    .pace_kept = CURVE(40,0.9, 60,1),
};

void power_topspin_risk(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    made->power = risk_power(a, well_timed(a, ease_to_play(a, &TOPSPIN_POWER_EASE), &RISK_POWER_TIMING)
        + inside_out_risk(a)
        + curve(me->meets.is_planted, 0,0, 1,0.1)
        + (curve(me->match.topspins, 0,0, 10,0.4) * a->skill[HAS_TOPSPIN_INVASION])
        + passing_shot_power(a));
}

void power_slice_risk(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float quality = well_timed(a, ease_to_play(a, &SLICE_POWER_EASE), &SLICE_POWER_TIMING)
        + (curve(me->meets.skill, 0,0.1, 0.6,0.2, 1,0.4) * me->meets.is_crossing)
        + curve(me->meets.is_planted, 0,0, 1,0.1)
        + (curve(me->match.slices, 0,0, 10,0.4) * a->skill[HAS_SLICE_INVASION]);
    made->power = risk_power(a, counters(a, &COUNTER_SLICE, a->skill[HAS_POWERFUL_SHOT_COUNTER]) * quality);
}

void power_flat_risk(const Among *a, ShotMade *made)
{
    const float quality = well_timed(a, ease_to_play(a, &FLAT_POWER_EASE), &FLAT_POWER_TIMING) + inside_out_risk(a) + passing_shot_power(a);
    made->power = risk_power(a, counters(a, &COUNTER_FLAT, a->skill[HAS_POWERFUL_SHOT_COUNTER]) * quality);
}

// ---- the risk shot played with the stick ----

static float ease_of_risk(const Among *a)
{
    const State *me = a->player;
    const float fast_and_low = curve(me->ball.speed, 0,0, 0.2,-0.4) * curve(a->ball->from_y, 0,1, 50,0.8, 80,0);
    const float inviting = as_share(me->shot.difficulty)
        * curve(a->ball->from_x, -1200,0, -800,0.4)
        * curve(a->ball->from_y, 60,0, 80,1, 180,1, 240,0);
    return as_share(curve(me->shot.difficulty, 0,0, 1,0.7) + curve(me->meets.skill, 0,0, 1,0.3) + fast_and_low + inviting);
}

void aim_risk(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float when_hard = curve(me->timing.at,
        -1,0.2, -0.7,0.2, -0.7,0.4, -0.4,0.4, -0.4,0.6, -0.1,0.6, -0.1,0.8, -0.05,0.8, -0.05,1, 0.05,1, 0.05,0.8, 0.1,0.8, 0.1,0.6,
        0.4,0.6, 0.4,0.4, 0.7,0.4, 0.7,0.2, 1,0.2);
    const float when_easy = curve(me->timing.at, -1,0.6, -0.3,0.6, -0.3,0.8, -0.05,0.8, -0.05,1, 0.05,1, 0.05,0.8, 0.3,0.8, 0.3,0.6, 1,0.6);
    const float fast_and_low = curve(me->ball.speed, 0,0, 0.2,-0.5) * curve(a->ball->from_y, 0,1, 50,0.9, 100,0.3);
    const float inviting = as_share(me->shot.difficulty)
        * curve(a->ball->from_x, -1400,0, -1000,0.4)
        * curve(a->ball->from_y, 60,0, 80,1, 180,1, 240,0.8);
    const float ease = as_share(curve(me->shot.difficulty, 0,0, 1,0.6) + curve(me->meets.skill, 0,0, 1,0.2) + fast_and_low + inviting);
    const float quality = mix(when_hard, when_easy, ease);
    const float stick_moved = curve(me->ball.stick_burst, -0.3,1, 0,0, 0.3,1);
    made->grade = mix(as_share(quality), as_share(quality), stick_moved);
}

void net_risk(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    made->net_chance = error_between(a, mix(
        curve(me->timing.at, -0.4,0.8, -0.2,0, 0.2,0, 0.4,0.8),
        curve(me->timing.at, -0.6,0.8, -0.3,0, 0.3,0, 0.6,0.8),
        ease_of_risk(a)));
}

void faults_risk(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float error = error_between(a, mix(
        curve(me->timing.at, -0.3,1, -0.1,0, 0.1,0, 0.3,1),
        curve(me->timing.at, -0.4,0.8, -0.2,0, 0.2,0, 0.4,0.8),
        ease_of_risk(a)));
    made->out_chance = error;
    made->beyond = along(&BEYOND_A_LITTLE, error);
}

void power_risk(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float fast_and_low = curve(a->ball->from_y, 0,1, 50,0.8, 100,0.2) * curve(me->ball.speed, 0,0, 0.2,-0.3);
    const float inviting = as_share(me->shot.difficulty)
        * curve(a->ball->from_x, -1200,0, -800,0.4)
        * curve(a->ball->from_y, 60,0.2, 80,1, 180,1, 240,0.5);
    const float ease = as_share(curve(me->shot.difficulty, 0,0, 1,0.6) + curve(me->meets.skill, 0,0, 1,0.2) + fast_and_low + inviting);
    const float timing = mix(
        curve(me->timing.at, -1,0, -0.8,0.2, -0.6,0.3, -0.3,0.5, -0.1,0.7, 0,1, 0.1,0.7, 0.3,0.5, 0.6,0.3, 0.8,0.2, 1,0),
        curve(me->timing.at, -1,0.8, -0.5,0.85, -0.2,0.9, 0,1, 0.2,0.9, 0.5,0.85, 1,0.8),
        ease);
    const float pace = mix(0.8f, curve(me->speed_weighed, 40,0.8, 100,1), curve(me->timing.at, -0.2,0, 0,1, 0.2,0));
    made->power = power_between(a, curve((me->rating.power * 0.8f) + (0.2f * me->meets.skill), 0,0.8, 1,1), as_share(timing * pace));
}
