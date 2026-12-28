// What several shots reckon in the same way.
#include "shots.h"

const Curve STEADIER = CURVE(5,1, 25,0.2);
const Curve STEADIER_TILL_15 = CURVE(5,1, 15,0.6);
const Curve MUCH_STEADIER = CURVE(5,1, 25,0);
const Curve BEYOND_A_LITTLE = CURVE(0,0, 0.8,0.4, 1,0.8);
const Curve BEYOND_SOON = CURVE(0,0, 0.2,0.2, 1,0.6);

const Counter COUNTER_SLICE = {
    .timing = CURVE(-1,0, -0.2,0.2, 0,1, 0.2,0.2, 1,0),
    .timing_skilled = CURVE(-1,0, -0.3,0.3, -0.1,1, 0.1,1, 0.3,0.3, 1,0),
    .pace_lost = CURVE(50,0.7, 80,0.9),
    .pace_kept = CURVE(50,0.8, 70,1),
};

const ByEase RISK_POWER_TIMING = {
    .hard = CURVE(-1,0.3, -0.6,0.4, -0.2,0.6, -0.05,0.8, 0,0.9, 0.05,0.7, 0.2,0.5, 1,0),
    .nearly_usual = CURVE(-1,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.2),
    .usual = CURVE(-1,0.8, -0.2,0.9, 0,1, 1,0.5),
    .easy = CURVE(-1,0.85, -0.2,0.9, 0,1, 1,0.5),
};
const float USUAL_STEPS[4] = { 0.3, 0.5, 0.7, 0.9 };

// ---- how easy the ball is ----

// Slow, at a good height and not from far behind the line: that invites him to hit.
static float invites(const Among *a, const Inviting *i, bool late_only)
{
    const State *me = a->player;
    return curve(a->ball->from_x, -i->outside,0, -i->inside,i->most, i->inside,i->most, i->outside,0)
        * along(&i->height, a->ball->from_y)
        * curve(me->ball.speed_at_contact, 30,1, 40,0)
        * (late_only ? curve(me->ball.ticks_after_bounce, 0,0, 15,0, 15,1, 20,1) : 1.0f);
}

float ease_of_ball(const Among *a, const Ease *e)
{
    const State *me = a->player;
    const float half_volley = mix(
        curve(me->ball.ticks_after_bounce, 0,e->half_volley[0], 15,e->half_volley[1], 20,0),
        curve(me->ball.ticks_after_bounce, 0,e->half_volley[2], 15,e->half_volley[3], 20,0),
        a->skill[HAS_SEMI_VOLLEY_KING]);
    return along(&e->height, a->ball->from_y)
        + invites(a, &e->inviting, e->late_only)
        + curve(me->ball.speed_at_contact, e->speed.from,0, e->speed.to,e->speed.costs)
        + e->usual
        + reaching(a, e->stretched[0], e->stretched[1])
        + half_volley
        + along(&e->tired, me->tired.vigor);
}

float late_and_low(const Among *a, const Curve *height) { return a->player->ball.slice_poison * along(height, a->ball->from_y); }

float on_the_run(const Among *a, const Run *r)
{
    const State *me = a->player;
    if (r->to == 0.0f) return 0.0f;
    return mix(curve(me->shot.ran, 300,0, 600,r->slow), curve(me->shot.ran, 300,0, 600,r->fast), curve(me->shot.ran_at, r->from,0, r->to,1));
}

static float out_wide(const Among *a, const Curve *unskilled)
{
    if (!unskilled->count) return 0.0f;
    return mix(
        along(unskilled, a->ball->from_z),
        curve(a->ball->from_z, -500,-0.3, -400,0, 400,0, 500,-0.3),
        curve(a->player->meets.skill, 0.2,0, 0.6,1));
}

float ease_to_play(const Among *a, const Ease *e)
{
    const State *me = a->player;
    const float ease = ease_of_ball(a, e)
        + late_and_low(a, &e->low_slice)
        + on_the_run(a, &e->run)
        + curve(me->press.held, 0.99,0, 1,e->full_charge)
        + (e->by_height ? me->ball.by_height : 0.0f)
        + curve(a->side->topspin_comes, 0,0, 1,e->topspin)
        + out_wide(a, &e->wide);
    return as_share(ease);
}

float ease_to_keep_in(const Among *a, const Ease *e)
{
    const State *me = a->player;
    const float ease = ease_of_ball(a, e)
        + curve(me->press.held, 0.99,0, 1,e->full_charge)
        + (a->skill[HAS_TENACIOUS_COCKROACH] * me->match.leads * e->leads)
        + late_and_low(a, &e->low_slice)
        + on_the_run(a, &e->run)
        + (a->mark[CLIP_PUTS_AWAY] ? e->puts_away : 0.0f);
    return as_share(ease);
}

// ---- timing ----

float well_timed(const Among *a, float ease, const ByEase *t)
{
    const float at = a->player->timing.at, usual = along(&t->usual, at);
    return by_ease_in_two(ease, along(&t->hard, at), t->nearly_usual.count ? along(&t->nearly_usual, at) : usual, usual, along(&t->easy, at));
}

float steadier(const Among *a, const Curve *long_rally)
{
    return mix(1.0f, along(long_rally, hits_in_rally(a)), a->skill[HAS_BETTER_ON_LONG_RALLIES]);
}

float mistimed(const Among *a, float ease, const BySkill *t, float skill)
{
    const float at = a->player->timing.at;
    const float unskilled = mix(along(&t->hard, at), along(&t->easy, at), ease);
    const float skilled = mix(along(&t->hard_skilled, at), along(&t->easy_skilled, at), ease);
    return mix(unskilled, skilled, skill);
}

float error_between(const Among *a, float mistake) { return mix(a->player->aim.error_least, a->player->aim.error_most, mistake); }

float charge_costs(const Among *a) { return curve(a->player->press.held, 0.7,0, 0.85,0.3, 0.95,0.6, 1,1); }

float time_left(const Among *a, const TimeLeft *t)
{
    const State *me = a->player;
    return mix(along(&t->hurried, me->swing.ticks_abreast), along(&t->unhurried, me->swing.ticks_abreast), curve(me->swing.ticks_to_ball, t->from,0, t->to,1));
}

// ---- aim ----

float in_steps(float quality, const float *to)
{
    return curve(quality, 0,0.2, to[0],0.2, to[0],0.4, to[1],0.4, to[1],0.6, to[2],0.6, to[2],0.8, to[3],0.8, to[3],1, 1,1);
}

float scatters(const Among *a, const Scatter *s, float well_struck)
{
    const float spread = a->player->aim.spread;
    return mix(curve(spread, 0,s->most, 0.5,s->half, 1,0), curve(spread, 0,s->well_struck, 1,0), well_struck);
}

float approaches(const Among *a, float worth) { return a->skill[HAS_APPROACH_SHOTS_EXPERT] * a->mark[CLIP_MOVES_TO_NET] * worth; }

// ---- power ----

float power_between(const Among *a, float strength, float quality)
{
    return mix(a->player->shot.power_least, a->player->shot.power_most, strength * quality);
}

float risk_power(const Among *a, float quality)
{
    const State *me = a->player;
    return power_between(a, curve((me->rating.power * 0.1f) + (0.9f * me->meets.skill), 0,0.75, 1,1), as_share(quality));
}

float counters(const Among *a, const Counter *c, float skill)
{
    const State *me = a->player;
    const float timing = mix(along(&c->timing, me->timing.at), along(&c->timing_skilled, me->timing.at), skill);
    return mix(along(&c->pace_lost, me->ball.speed_at_contact), along(&c->pace_kept, me->ball.speed_at_contact), timing);
}

float charged_up(const Among *a, float worth)
{
    const State *me = a->player;
    const float charge = mix(
        curve(me->press.held, 0,0, 0.7,0, 0.7,0.9, 0.9,0.95, 1,1),
        curve(me->press.held, 0,0, 0.7,0, 0.7,0.95, 0.9,1),
        a->skill[HAS_INSTANT_ROCKET]);
    return curve(charge, 0,0, 1,worth);
}

// ---- talents ----

// A shot past an opponent who stands at the net.
static float passes(const Among *a, float worth)
{
    return curve(a->player->other_place.x, -800,0, -600,0, -600,1, 600,1, 600,0, 800,0) * worth;
}

float passing_shot_finesse(const Among *a)
{
    return passes(a, a->skill[HAS_PASSING_SHOT_SNIPER] * curve(a->player->timing.at, -0.7,0.4, -0.3,0.6, 0.3,0.6, 0.7,0.4));
}

float passing_shot(const Among *a)
{
    return passes(a, a->skill[HAS_PASSING_SHOT_SNIPER] * curve(a->player->timing.at, -1,0.4, -0.7,0.6, -0.3,0.8, 0.3,0.8, 0.7,0.6, 1,0.4));
}

float passing_shot_power(const Among *a)
{
    return passes(a, a->skill[HAS_CRUSHING_PASSING_SHOT] * curve(a->player->timing.at, -0.7,0.2, -0.3,0.3, 0,0.4, 0.3,0.3, 0.7,0.2));
}

float inside_out_power(const Among *a)
{
    const State *me = a->player;
    return me->meets.is_crossing
        * curve(curve(me->meets.skill, 0,0.8, 0.5,1) + a->skill[HAS_INSIDE_OUT_MASTER], 0,0.6, 1,0.8);
}

float inside_out_risk(const Among *a)
{
    const State *me = a->player;
    return me->meets.is_crossing
        * curve(curve(me->meets.skill, 0,0.1, 0.6,0.2, 1,0.4) + a->skill[HAS_INSIDE_OUT_MASTER], 0,0.1, 0.6,0.2, 1,0.3);
}

// To the side he aims at, when the opponent stands far from it.
float open_court(const Among *a, float worth)
{
    const State *me = a->player;
    const float left = me->room.left * curve(me->other_place.z, 0,0, 300,0, 300,worth, 400,worth);
    const float right = me->room.right * curve(me->other_place.z, -400,worth, -300,worth, -300,0, 0,0);
    return (left + right) * a->skill[HAS_FATALITY];
}
