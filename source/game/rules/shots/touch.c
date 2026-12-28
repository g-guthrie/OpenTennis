// The drop shot and the lob.
// Each function reads the records in Among and fills in its part of the shot. The numbers are the original's; change them as you like.
#include "shots.h"

// ---- the drop shot ----

static const Ease DROP_AIM_EASE = {
    .height = CURVE(0,-0.5, 50,-0.4, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 35, 50, -0.8 },
    .usual = 0.8, .stretched = { -0.8, -0.6 }, .half_volley = { -0.6, -0.4, -0.6, -0.4 },
    .tired = CURVE(0,-0.2, 0.2,-0.1, 0.6,0), .low_slice = CURVE(0,-0.3, 60,-0.2, 100,-0.15, 120,0), .run = { -0.4, -0.8, 3, 6 },
};
static const ByEase DROP_AIM_TIMING = {
    .hard = CURVE(-1,0.1, -0.2,0.2, -0.05,0.3, 0,0.4, 0.05,0.3, 0.2,0.2, 1,0),
    .usual = CURVE(-1,0.2, -0.2,0.5, -0.05,0.7, 0,0.9, 0.05,0.7, 0.2,0.4, 1,0.1),
    .easy = CURVE(-1,0.2, -0.2,0.6, -0.05,0.8, 0,1, 0.05,0.8, 0.2,0.6, 1,0),
};
static const Ease DROP_FAULTS_EASE = {
    .height = CURVE(0,-0.2, 100,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.5, -0.3, -0.5, -0.3 },
    .tired = CURVE(0,-0.2, 0.2,-0.1, 1,0),
};
static const BySkill DROP_FAULTS_TIMING = {
    .hard = CURVE(-1,0.8, -0.4,0.6, -0.2,0.2, 0,0, 0.2,0.2, 0.4,0.8, 1,1),
    .easy = CURVE(-0.4,0.6, -0.1,0, 0.1,0, 0.4,0.8),
    .hard_skilled = CURVE(-1,0.7, -0.4,0.5, -0.2,0.15, 0,0, 0.2,0.15, 0.4,0.7, 1,0.9),
    .easy_skilled = CURVE(-0.4,0.4, -0.2,0, 0.2,0, 0.4,0.6),
};
static const Ease DROP_POWER_EASE = {
    .height = CURVE(0,-0.5, 40,-0.4, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .late_only = true, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.5, -0.3, -0.5, -0.3 },
    .tired = CURVE(0,-0.1, 0.2,0),
};

void aim_drop_shot(const Among *a, ShotMade *made)
{
    const float timing = well_timed(a, ease_to_play(a, &DROP_AIM_EASE), &DROP_AIM_TIMING);
    made->falls_short = 0.0f;
    made->grade = in_steps(as_share(timing + (a->skill[HAS_DROP_SHOT_ARTIST] * 0.2f)), USUAL_STEPS);
}

void net_drop_shot(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    made->net_chance = error_between(a, (me->room.deep * curve(a->ball->from_y, 90,0.5, 100,0)) + as_share(me->room.sideways));
}

void faults_drop_shot(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float mistake = mistimed(a, ease_to_keep_in(a, &DROP_FAULTS_EASE), &DROP_FAULTS_TIMING, me->meets.skill);
    const float error = error_between(a, as_share(mistake - (a->skill[HAS_DROP_SHOT_ARTIST] * 0.3f)) * steadier(a, &MUCH_STEADIER));
    made->out_chance = error;
    made->beyond = curve(error, 0,0, 0.2,0.5, 0.6,0.8, 1,1);
}

static const Counter TOUCH_COUNTER = {
    .timing = CURVE(-1,0, -0.2,0.2, 0,1, 0.2,0.2, 1,0),
    .timing_skilled = CURVE(-1,0, -0.3,0.3, -0.1,1, 0.1,1, 0.3,0.3, 1,0),
    .pace_lost = CURVE(30,0.85, 60,0.95),
    .pace_kept = CURVE(30,0.9, 60,1),
};

static float touch_power(const Among *a, const Ease *e)
{
    const float quality = well_timed(a, ease_to_play(a, e), &RISK_POWER_TIMING)
        + inside_out_risk(a)
        + curve(a->player->meets.is_planted, 0,0, 1,0.1);
    return risk_power(a, counters(a, &TOUCH_COUNTER, a->skill[HAS_POWERFUL_SHOT_COUNTER]) * quality);
}

void power_drop_shot(const Among *a, ShotMade *made) { made->power = touch_power(a, &DROP_POWER_EASE); }

// ---- the lob ----

static const Ease LOB_AIM_EASE = {
    .height = CURVE(0,-0.4, 50,-0.2, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.4, -0.2 }, .half_volley = { -0.4, -0.2, -0.4, -0.2 },
    .tired = CURVE(0,-0.2, 0.4,0), .low_slice = CURVE(0,-0.3, 60,-0.2, 100,-0.15, 120,0), .run = { -0.2, -0.6, 3, 6 },
};
static const ByEase LOB_AIM_TIMING = {
    .hard = CURVE(-1,0.2, -0.2,0.4, -0.05,0.6, 0,0.7, 0.05,0.6, 0.2,0.4, 1,0),
    .usual = CURVE(-1,0.6, -0.2,0.7, -0.1,0.8, 0,1, 0.1,0.8, 0.2,0.7, 1,0.5),
    .easy = CURVE(-1,0.7, -0.2,0.8, 0,1, 0.2,0.8, 1,0.6),
};
static const Ease LOB_FAULTS_EASE = {
    .height = CURVE(0,-0.5, 50,-0.2, 80,0),
    .inviting = { 1300, 1100, 0.2, CURVE(0,0, 100,1, 200,1, 250,0.8) }, .speed = { 40, 60, -0.6 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.2, -0.1 },
    .tired = CURVE(0,-0.3, 0.2,-0.1, 0.4,0),
};
static const BySkill LOB_FAULTS_TIMING = {
    .hard = CURVE(-1,1, -0.4,0.6, -0.2,0.2, 0,0, 0.2,0.2, 0.4,0.8, 1,1),
    .easy = CURVE(-1,0.2, -0.4,0.1, -0.2,0, 0.2,0, 1,0.4),
    .hard_skilled = CURVE(-1,0.6, -0.4,0.4, -0.2,0.1, -0.1,0, 0.1,0, 0.2,0.1, 0.4,0.6),
    .easy_skilled = CURVE(0.2,0, 0.4,0.05),
};
static const Ease LOB_POWER_EASE = {
    .height = CURVE(0,-0.5, 50,-0.4, 80,0),
    .inviting = { 1400, 1100, 0.2, CURVE(0,0, 100,1, 180,1, 250,0.6) }, .late_only = true, .speed = { 40, 60, -0.8 },
    .usual = 0.8, .stretched = { -0.6, -0.2 }, .half_volley = { -0.5, -0.3, -0.5, -0.3 },
    .tired = CURVE(0,-0.1, 0.2,0),
};

void aim_lob(const Among *a, ShotMade *made)
{
    static const Scatter USUAL = { 400, 200, 100 }, DEEP = { 600, 400, 200 };
    const State *me = a->player;
    const float passes = curve(me->other_place.x, -800,0, -600,0, -600,1, 600,1, 600,0, 800,0)
        * (a->skill[HAS_PASSING_SHOT_SNIPER] * curve(me->timing.at, -0.2,0, 0,0.2, 0.2,0));
    const float quality = as_share(well_timed(a, ease_to_play(a, &LOB_AIM_EASE), &LOB_AIM_TIMING) + passes);
    const float well_struck = curve(quality, 0.5,0, 1,1);
    made->grade = in_steps(quality, USUAL_STEPS);
    made->falls_short = mix(scatters(a, &USUAL, well_struck), scatters(a, &DEEP, well_struck), me->room.deep);
}

void net_lob(const Among *a, ShotMade *made) { made->net_chance = 0.0f; }

void faults_lob(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float full_charge = mix(curve(me->press.held, 0.9,0, 1,-0.4), curve(me->press.held, 0.9,0, 1,-0.2), me->meets.skill);
    const float ease = ease_of_ball(a, &LOB_FAULTS_EASE)
        + full_charge
        + (a->skill[HAS_TENACIOUS_COCKROACH] * me->match.leads * 0.2f)
        + reaching(a, -0.4f, -0.2f);
    const float mistake = mistimed(a, as_share(ease), &LOB_FAULTS_TIMING, me->meets.skill);
    const float error = error_between(a, mistake * steadier(a, &STEADIER_TILL_15));
    made->out_chance = error;
    made->beyond = along(&BEYOND_SOON, error);
}

// The better it is hit, the softer it goes.
void power_lob(const Among *a, ShotMade *made) { made->power = curve(touch_power(a, &LOB_POWER_EASE), 0,1, 1,0); }
