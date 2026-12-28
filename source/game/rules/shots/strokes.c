// The nine strokes from the ground go by one reckoning. The numbers that make them differ are in stroke_numbers.c.
#include "shots.h"

static const GroundStroke *stroke_of(const Among *a) { return SHOT_FORMULAS[a->player->shot.rule - 1].stroke; }

// ---- aim ----

static float talents_help(const Among *a, const StrokeAim *aim)
{
    const Talents *t = &aim->talents;
    const State *me = a->player;
    const float inside_out = a->skill[t->inside_out_by_topspin ? HAS_TOPSPIN_INVASION : HAS_INSIDE_OUT_MASTER];
    const float charge = me->press.held >= 0.7f ? curve(me->match.full_serves, 2,0, 6,1) : 0.0f;
    return (aim->is_finesse ? passing_shot_finesse(a) : passing_shot(a))
        + open_court(a, aim->is_finesse ? 0.3f : 0.15f)
        + approaches(a, t->approach)
        + t->inside_out * inside_out * me->meets.is_crossing
        + t->wrong_foot * as_share(a->skill[HAS_WRONG_FOOT_EXPERT] * me->ball.wrong_foots)
        + t->slices * a->skill[HAS_SLICE_INVASION] * as_share(me->match.slices / 10)
        + t->topspins * a->skill[HAS_TOPSPIN_INVASION] * as_share(me->match.topspins / 10)
        + t->leads * a->skill[HAS_TENACIOUS_COCKROACH] * me->match.leads
        + t->game_point * a->skill[HAS_SMELL_OF_BLOOD] * me->match.is_game_point
        + t->on_a_run * a->skill[HAS_HIGHLY_FLAMMABLE] * me->match.on_a_run
        + t->late_in_the_match * a->skill[HAS_DIESEL_HARD_HITTER] * charge;
}

// Topspin drops at the feet of one who stands at the net.
static float dips(const Among *a, float quality)
{
    const State *me = a->player;
    return fabsf(me->other_place.x) < 400 ? me->room.deep * curve(quality, 0.4,50, 1,100) : 0.0f;
}

// Sets the grade, and how far the shot falls short.
void aim_stroke(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const StrokeAim *aim = &stroke_of(a)->aim;
    const float skill = me->meets.skill;
    const float quality = as_share(well_timed(a, ease_to_play(a, &aim->ease), &aim->timing)
        + mix(aim->planted[0], aim->planted[1], skill) * as_share(me->meets.is_planted)
        + within(talents_help(a, aim), 0.0f, 0.3f)
        + (a->mark[CLIP_PUTS_AWAY] ? aim->puts_away : 0.0f));
    const float well_struck = along(&aim->well_struck, quality);
    made->grade = mix(in_steps(quality, aim->steps[0]), in_steps(quality, aim->steps[1]), skill);
    made->falls_short = mix(scatters(a, &aim->scatter[0], well_struck), scatters(a, &aim->scatter[1], well_struck), me->room.deep)
        + (aim->dips ? dips(a, quality) : 0.0f);
}

// ---- faults ----

void faults_stroke(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const StrokeFaults *f = &stroke_of(a)->faults;
    const float skill = f->by_charge ? charge_costs(a) : me->meets.skill;
    const float error = error_between(a, mistimed(a, ease_to_keep_in(a, &f->ease), &f->timing, skill) * steadier(a, f->long_rally));
    made->out_chance = error < f->out_from ? 0.0f : at_most(error, 1.0f);
    made->beyond = along(f->beyond, error);
}

void net_with_spin(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float run = mix(curve(me->shot.ran_at, 2,1, 6,-0.5), curve(me->shot.ran_at, 2,1, 6,0), curve(me->shot.ran, 2,0, 8,1));
    const float ease = as_share(
        run
        + curve(me->ball.speed_at_contact, 50,0, 100,-0.5)
        + (me->room.shallow * curve(a->ball->from_y, 180,0, 250,-0.5))
        + curve(me->ball.ticks_after_bounce, 0,-0.5, 10,0)
        + curve(me->meets.skill, 0,0, 1,0.3)
        + 1.0f);
    const float timing = mix(
        curve(me->timing.at, -0.8,0.2, -0.3,0, 0.3,0, 0.8,0.2),
        curve(me->timing.at, -1,0.05, -0.9,0, 0.9,0, 1,0.05),
        ease);
    made->net_chance = error_between(a, timing);
}

void net_flat(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float inviting = curve(a->ball->from_x, 800,0.2, 1200,0)
        * curve(a->ball->from_y, 60,0, 100,1, 180,1, 250,0.8)
        * curve(me->ball.speed_at_contact, 30,1, 50,0);
    const float ease = curve(
        curve(me->shot.ran_at, 2,0, 6,-0.05)
        + (me->room.deep * curve(a->ball->from_y, 50,-0.05, 60,0))
        + 0.8f
        + (me->room.shallow * curve(a->ball->from_y, 50,-0.8, 60,0))
        + inviting,
        0,0, 0.8,1);
    const float timing = mix(
        curve(me->timing.at, -0.8,0.2, -0.3,0, 0.3,0, 0.8,0.2),
        curve(me->timing.at, -1,0.05, -0.9,0, 0.9,0, 1,0.05),
        ease);
    made->net_chance = error_between(a, timing);
}

// ---- power ----

static float strength_of(const Among *a, const StrokePower *p)
{
    const State *me = a->player;
    const float power = p->is_tamed ? 0.95f * as_share(me->rating.power) : me->rating.power;
    return p->strength.by_power * power + p->strength.by_skill * me->meets.skill;
}

static float usual_hit(const Among *a, const StrokePower *p)
{
    const float quality = well_timed(a, ease_to_play(a, &p->ease), &p->timing)
        + as_share(approaches(a, p->approach))
        + along(&p->on_a_run_adds, a->skill[HAS_HIGHLY_FLAMMABLE] * a->player->match.on_a_run * p->on_a_run);
    return p->counter ? quality * counters(a, p->counter, a->skill[HAS_POWERFUL_SHOT_COUNTER]) : quality;
}

// With all he has: by the charge first, then the timing.
static float full_hit(const Among *a, const StrokePower *p)
{
    const FullHit *f = p->full;
    const State *me = a->player;
    const float ease = ease_to_play(a, &p->ease), timing = mix(along(&f->hard, me->timing.at), along(&f->easy, me->timing.at), ease);
    return charged_up(a, mix(f->charged[0], f->charged[1], ease))
        + mix(f->timed[0], f->timed[1], ease) * as_share(timing)
        + inside_out_power(a)
        + approaches(a, p->approach)
        + f->planted * as_share(me->meets.is_planted)
        + f->slices * a->skill[HAS_SLICE_INVASION] * as_share(me->match.slices / 10)
        + f->topspins * a->skill[HAS_TOPSPIN_INVASION] * as_share(me->match.topspins / 10)
        + (f->passes ? passing_shot_power(a) : 0.0f);
}

void power_stroke(const Among *a, ShotMade *made)
{
    const StrokePower *p = &stroke_of(a)->power;
    const float strength = strength_of(a, p), quality = as_share(p->full ? full_hit(a, p) : usual_hit(a, p));
    float power = power_between(a, along(&p->strength.gives, strength), quality);
    if (a->mark[CLIP_PUTS_AWAY]) power = at_least(power, p->puts_away_from);
    if (p->most_without_strength) power = mix(at_most(power, p->most_without_strength), power, strength);
    made->power = power;
}

void variation_topspin(const Among *a, ShotMade *made)
{
    made->variation = curve(made->power, 0,0, 0.3,0.3, 0.5,0.6, 1,1);
}
