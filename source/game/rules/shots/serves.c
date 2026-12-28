// The serves.
// Each function reads the records in Among and fills in its part of the shot. The numbers are the original's; change them as you like.
#include "shots.h"

static float by_serve(const Among *a, float unskilled, float skilled) { return mix(unskilled, skilled, a->player->rating.serve); }

static float focus(const Among *a, float worth) { return curve(a->skill[HAS_FOCUS_SERVICE] * a->player->match.leads, 0,0, 1,worth); }

static float good_for(const Among *a) { return curve(a->player->rating.serve, 0,0.5, 1,1); }

// How far the aim strays, by the spread; a fresh and good server strays less.
static float strays(const Among *a, float most, float steady)
{
    return mix(curve(a->player->aim.spread, 0,-most, 0.2,-most / 2, 0.5,0, 0.8,most / 2, 1,most), 0.0f, steady);
}

static float fresh(const Among *a) { return curve(a->player->tired.vigor, 0,-0.5, 0.2,-0.2, 0.7,-0.1, 1,0) + good_for(a); }

static float fresh_enough_for_power(const Among *a) { return curve(a->player->tired.vigor, 0.5,-0.4, 0.6,-0.2, 0.7,-0.1, 1,0) + good_for(a); }

// 1 for a serve aimed nearer to the net than from.
static float too_short(const Among *a, float from, float to) { return curve(a->player->aim.target.x, 0,1, from,1, from,0, to,0); }

// ---- aim ----

static void aims(const Among *a, ShotMade *made, float quality)
{
    const State *me = a->player;
    const float kept = as_share(quality);
    const float late_in_the_game = mix(kept, curve(quality, 0,0, 0.5,0.7, 0.9,0.975, 1,1), curve(me->match.points_in_game, 0,0, 4,1));
    made->falls_short = 0.0f;
    made->grade = mix(kept, late_in_the_game, a->skill[HAS_DIESEL_SERVER]);
}

static float aim_finesse(const Among *a)
{
    const float at = as_share(a->player->aim.strength + strays(a, 0.2f, fresh(a)));
    return by_serve(a, curve(at, 0,0, 0.35,0.5, 0.45,0.9, 0.5,1), curve(at, 0,0, 0.25,0.5, 0.35,0.9, 0.5,1)) + focus(a, 0.1f);
}

static float aim_usual(const Among *a)
{
    const float at = as_share(a->player->aim.strength);
    return by_serve(a, curve(at, 0,0, 0.3,0.3, 0.45,0.7, 0.5,1), curve(at, 0,0, 0.25,0.3, 0.4,0.7, 0.5,1)) + focus(a, 0.1f);
}

static float aim_power(const Among *a)
{
    const float at = as_share(strays(a, 0.1f, fresh_enough_for_power(a)) + a->player->aim.strength);
    return by_serve(a, curve(at, 0,0, 0.35,0.3, 0.475,0.5, 0.5,1), curve(at, 0,0, 0.3,0.3, 0.45,0.5, 0.5,1)) + focus(a, 0.1f);
}

static float spin_talent(const Among *a) { return a->skill[HAS_SPIN_SERVE_MASTER] * 0.1f; }

void aim_serve_flat_finesse(const Among *a, ShotMade *made) { aims(a, made, aim_finesse(a)); }
void aim_serve_spin_finesse(const Among *a, ShotMade *made) { aims(a, made, aim_finesse(a) + spin_talent(a)); }
void aim_serve_flat_medium(const Among *a, ShotMade *made) { aims(a, made, aim_usual(a)); }
void aim_serve_spin_medium(const Among *a, ShotMade *made) { aims(a, made, aim_usual(a) + spin_talent(a)); }
void aim_serve_flat_powerful(const Among *a, ShotMade *made) { aims(a, made, aim_power(a)); }
void aim_serve_spin_powerful(const Among *a, ShotMade *made) { aims(a, made, aim_power(a) + spin_talent(a)); }

void aim_advanced_serve(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float at = as_share(strays(a, 0.1f, fresh(a)) + me->aim.strength);
    const float hit_on_the_moment = a->skill[HAS_SERVE_STICK_BERSERKER] * curve(me->shot.toss_timing, -0.1,0, 0,1, 0.1,0) * 0.1f;
    aims(a, made, by_serve(a, curve(at, 0,0, 0.3,0.3, 0.45,0.6, 0.5,1), curve(at, 0,0, 0.25,0.3, 0.4,0.6, 0.5,1))
        + (a->skill[HAS_FOCUS_SERVICE] * me->match.leads * 0.1f)
        + hit_on_the_moment);
}

// ---- without much power ----

void net_serve(const Among *a, ShotMade *made) { made->net_chance = too_short(a, 450, 500) * a->player->is_human; }

void faults_serve_finesse(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float fresh_longer = curve(me->tired.vigor, 0,-0.5, 0.2,-0.2, 0.8,-0.1, 1,0) + good_for(a);
    const float over = (strays(a, 0.2f, fresh_longer) + me->aim.strength) - 0.5f;
    const float over_the_line = (strays(a, 0.2f, fresh(a)) + me->aim.strength) - 0.5f;
    made->beyond = along(&BEYOND_A_LITTLE, curve(over, 0,0, 0.5,1));
    made->out_chance = as_share(too_short(a, 450, 500) + curve(over_the_line, -1,0, 0,0, 0,1, 1,1)) * me->is_human;
}

void faults_serve_medium(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float over = me->aim.strength - 0.5f;
    made->beyond = along(&BEYOND_A_LITTLE, curve(over, 0,0, 0.5,1));
    made->out_chance = as_share(too_short(a, 450, 500) + curve(over, -1,0, 0,0, 0,1, 1,1)) * me->is_human;
}

static void hits(const Among *a, ShotMade *made, float strength, float toss)
{
    const float power = as_share(strength * as_share(toss + focus(a, 0.2f)));
    made->variation = power;
    made->power = power;
}

void power_serve(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float held = me->shot.toss_hold;
    hits(a, made, curve((me->rating.power * 0.4f) + (me->rating.serve * 0.6f), 0,0.1, 1,0.4),
        by_serve(a, curve(held, 0,0, 0.15,0.1, 0.7,1), curve(held, 0,0.1, 0.15,0.2, 0.7,1)));
}

// ---- with power, and the serve by the stick ----

// How badly the toss was met, by its timing.
typedef struct TossHeld {
    Curve usual, fresh;
} TossHeld;

typedef struct PowerServe {
    TossHeld into_net, beyond, out;
    float net_from; // the target may not be nearer to the net
} PowerServe;

static const PowerServe POWERFUL_SERVE = {
    .into_net = { CURVE(-1,1, -0.3,1, -0.3,0, 0.8,0, 0.8,1, 1,1), CURVE(-1,1, -0.4,1, -0.4,0, 0.9,0, 0.9,1, 1,1) },
    .beyond = { CURVE(-0.4,1, -0.1,0, 0.1,0, 0.4,1), CURVE(-0.6,1, -0.3,0, 0.3,0, 0.6,1) },
    .out = { CURVE(-1,1, -0.3,1, -0.3,0, 0.8,0, 0.8,1, 1,1), CURVE(-1,1, -0.4,1, -0.4,0, 0.9,0, 0.9,1, 1,1) },
    .net_from = 450,
};
static const PowerServe ADVANCED_SERVE = {
    .into_net = { CURVE(-1,1, -0.2,1, -0.2,0, 0.2,0, 0.2,1, 1,1), CURVE(-1,1, -0.4,1, -0.4,0, 0.4,0, 0.4,1, 1,1) },
    .beyond = { CURVE(-0.6,1, -0.2,0, 0.5,0, 0.7,1), CURVE(-0.8,1, -0.4,0, 0.6,0, 0.8,1) },
    .out = { CURVE(-1,1, -0.2,1, -0.2,0, 0.6,0, 0.6,1, 1,1), CURVE(-1,1, -0.4,1, -0.4,0, 0.8,0, 0.8,1, 1,1) },
    .net_from = 475,
};

// 1 if the toss was met badly, else 0.
static float bad_toss(const Among *a, const TossHeld *t)
{
    const float at = a->player->shot.toss_timing;
    return curve(mix(along(&t->usual, at), along(&t->fresh, at), fresh_enough_for_power(a)), 0,0, 0.5,0, 0.5,1, 1,1);
}

static void nets(const Among *a, ShotMade *made, const PowerServe *s)
{
    const State *me = a->player;
    made->net_chance = as_share(
        (too_short(a, 400, 450) * me->is_human)
        + bad_toss(a, &s->into_net)
        + too_short(a, s->net_from, 500));
}

static void errs(const Among *a, ShotMade *made, const PowerServe *s)
{
    const State *me = a->player;
    const float over = me->aim.strength - 0.5f;
    made->beyond = along(&BEYOND_A_LITTLE, bad_toss(a, &s->beyond) + curve(over, 0,0, 0.5,1));
    made->out_chance = curve(over + bad_toss(a, &s->out) + too_short(a, s->net_from, 500), -1,0, 0,0, 0,1, 1,1) * me->is_human;
}

void net_serve_powerful(const Among *a, ShotMade *made) { nets(a, made, &POWERFUL_SERVE); }
void net_advanced_serve(const Among *a, ShotMade *made) { nets(a, made, &ADVANCED_SERVE); }
void faults_serve_powerful(const Among *a, ShotMade *made) { errs(a, made, &POWERFUL_SERVE); }
void faults_advanced_serve(const Among *a, ShotMade *made) { errs(a, made, &ADVANCED_SERVE); }

void power_serve_powerful(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float at = me->shot.toss_timing;
    hits(a, made, curve((me->rating.power * 0.4f) + (me->rating.serve * 0.6f), 0,0.4, 1,1), by_serve(a,
        curve(at, -1,0.7, -0.2,0.75, -0.05,0.8, 0,1, 0.05,0.8, 0.2,0.75, 1,0.7),
        curve(at, -1,0.8, -0.2,0.85, -0.05,0.9, 0,1, 0.05,0.9, 0.2,0.85, 1,0.8)));
}

void power_advanced_serve(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float at = me->shot.toss_timing;
    hits(a, made, curve((me->rating.power * 0.6f) + (me->rating.serve * 0.4f), 0,0.5, 1,1), by_serve(a,
        curve(at, -1,0.4, -0.4,0.5, -0.1,0.7, 0,1, 0.1,0.7, 0.4,0.5, 1,0.3),
        curve(at, -1,0.5, -0.4,0.6, -0.1,0.8, 0,1, 0.1,0.8, 0.4,0.6, 1,0.4)));
}
