// The volleys and the smash.
// The four volleys share one reckoning; a table per volley says what differs. The numbers are the original's; change them as you like.
#include "shots.h"

// How easy the volley is, from 0 to 1.
typedef struct VolleyEase {
    Curve speed, height, height_skilled; // skilled: with the talent for low volleys; as height, if left out
    TimeLeft time;
    float reflex;
    Curve tired;
} VolleyEase;

typedef struct Volley {
    struct {
        VolleyEase ease;
        BySkill timing;
        float talents_most;
    } aim;
    struct {
        VolleyEase ease;
        BySkill timing;
        float out_from; // 0: out as soon as there is an error
    } faults;
    struct {
        VolleyEase ease;
        Curve low, low_skilled; // what a low ball takes off
        BySkill timing;
        Curve pace_lost, pace_kept;
        float weakest;
    } power;
} Volley;

static const Volley POWER_VOLLEY = {
    .aim = {
        .ease = {
            .speed = CURVE(40,0.1, 60,0, 120,-0.6),
            .height = CURVE(50,-0.6, 80,-0.4, 100,-0.2, 110,0, 180,0, 250,0.2),
            .height_skilled = CURVE(50,-0.4, 80,-0.2, 100,-0.1, 110,0, 180,0, 250,0.2),
            .time = { CURVE(100,-0.2, 300,-0.4), CURVE(100,0, 400,-0.1), 20, 60 },
            .reflex = -0.4, .tired = CURVE(0,-0.2, 0.2,-0.1, 0.6,0),
        },
        .timing = {
            .hard = CURVE(-1,0.1, -0.2,0.3, -0.05,0.6, 0.05,0.6, 0.2,0.2, 1,0),
            .easy = CURVE(-1,0.4, -0.2,0.6, -0.05,0.7, 0,0.8, 0.05,0.7, 0.2,0.5, 1,0.2),
            .hard_skilled = CURVE(-1,0.2, -0.2,0.5, -0.05,0.7, 0,0.8, 0.05,0.7, 0.2,0.3, 1,0),
            .easy_skilled = CURVE(-1,0.6, -0.2,0.7, -0.1,0.8, 0,1, 0.1,0.8, 0.2,0.7, 1,0.5),
        },
        .talents_most = 0.4,
    },
    .faults = {
        .ease = {
            .speed = CURVE(40,0.2, 60,0, 120,-0.5),
            .height = CURVE(50,-0.5, 100,0, 180,0, 250,0.2),
            .height_skilled = CURVE(50,-0.4, 100,0, 180,0, 250,0.2),
            .time = { CURVE(100,-0.2, 300,-0.4), CURVE(100,0, 500,-0.1), 30, 90 },
            .reflex = -0.4,
        },
        .timing = {
            .hard = CURVE(-0.2,0.4, -0.1,0, 0.1,0, 0.2,0.5),
            .easy = CURVE(-1,0.2, -0.4,0, 0.4,0, 1,0.3),
            .hard_skilled = CURVE(-0.4,0.2, -0.2,0, 0.2,0, 0.4,0.3),
            .easy_skilled = CURVE(0.6,0, 1,0.1),
        },
        .out_from = 0.15,
    },
    .power = {
        .ease = {
            .speed = CURVE(40,0.1, 60,0, 120,-0.4),
            .height = CURVE(0,-0.5, 50,-0.3, 100,0, 180,0, 250,0.1),
            .time = { CURVE(100,-0.2, 300,-0.4), CURVE(100,0, 400,-0.1), 30, 60 },
            .reflex = -0.4,
        },
        .low = CURVE(50,-0.4, 100,-0.15, 110,0),
        .low_skilled = CURVE(50,-0.2, 100,-0.1, 110,0),
        .timing = {
            .hard = CURVE(-1,0.2, -0.6,0.25, -0.2,0.4, -0.1,0.6, 0,0.9, 0.1,0.5, 0.3,0.2, 0.5,0.1, 0.8,0),
            .easy = CURVE(-1,0.7, -0.6,0.9, 0,1, 0.6,0.8, 1,0.6),
            .hard_skilled = CURVE(-1,0.3, -0.6,0.35, -0.2,0.5, -0.1,0.7, 0,1, 0.1,0.7, 0.3,0.4, 0.5,0.2, 0.8,0.05, 1,0),
            .easy_skilled = CURVE(-1,0.9, -0.6,0.95, 0,1, 0.6,0.9, 1,0.8),
        },
        .pace_lost = CURVE(40,0.9, 80,1), .pace_kept = CURVE(40,0.95, 80,1), .weakest = 0.9,
    },
};

static const Volley STANDARD_VOLLEY = {
    .aim = {
        .ease = {
            .speed = CURVE(40,0.1, 60,0, 120,-0.6),
            .height = CURVE(0,-0.6, 50,-0.4, 100,0, 180,0, 250,0.2),
            .height_skilled = CURVE(0,-0.3, 50,-0.2, 100,0, 180,0, 250,0.2),
            .time = { CURVE(100,-0.2, 300,-0.4), CURVE(100,0, 400,-0.1), 20, 60 },
            .reflex = -0.4, .tired = CURVE(0,-0.2, 0.2,-0.1, 0.6,0),
        },
        .timing = {
            .hard = CURVE(-1,0.1, -0.2,0.3, -0.05,0.6, 0.05,0.6, 0.2,0.2, 1,0),
            .easy = CURVE(-1,0.3, -0.2,0.5, -0.1,0.6, 0,0.8, 0.2,0.4, 1,0.2),
            .hard_skilled = CURVE(-1,0.2, -0.2,0.5, -0.05,0.7, 0,0.8, 0.05,0.7, 0.2,0.3, 1,0),
            .easy_skilled = CURVE(-1,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.5),
        },
        .talents_most = 0.4,
    },
    .faults = {
        .ease = {
            .speed = CURVE(60,0.2, 80,0, 140,-0.5),
            .height = CURVE(50,-0.2, 100,0, 180,0, 250,0.2),
            .height_skilled = CURVE(50,-0.1, 100,0, 180,0, 250,0.2),
            .time = { CURVE(100,-0.2, 400,-0.4), CURVE(100,0, 500,-0.1), 30, 90 },
            .reflex = -0.2,
        },
        .timing = {
            .hard = CURVE(-0.6,0.1, -0.2,0, 0.2,0, 0.6,0.3),
            .easy = CURVE(-1,0.05, -0.6,0, 0.6,0, 1,0.05),
            .hard_skilled = CURVE(-0.8,0.05, -0.4,0, 0.4,0, 0.8,0.15),
        },
        .out_from = 0.1,
    },
    .power = {
        .ease = {
            .speed = CURVE(40,0.1, 120,-0.3),
            .height = CURVE(0,-0.4, 50,-0.3, 80,0, 180,0, 250,0.1),
            .time = { CURVE(100,-0.1, 300,-0.3), CURVE(100,0, 400,-0.1), 30, 60 },
            .reflex = -0.4,
        },
        .low = CURVE(50,-0.3, 100,-0.1, 110,0),
        .low_skilled = CURVE(50,-0.1, 100,-0.05, 110,0),
        .timing = {
            .hard = CURVE(-1,0.2, -0.6,0.25, -0.2,0.4, -0.1,0.6, 0,0.9, 0.1,0.5, 0.3,0.2, 0.5,0.1, 0.8,0),
            .easy = CURVE(-0.7,0.9, -0.3,0.95, 0,1, 0.3,0.95, 0.7,0.9, 1,0.8),
            .hard_skilled = CURVE(-1,0.3, -0.6,0.35, -0.2,0.5, -0.1,0.7, 0,1, 0.1,0.7, 0.3,0.4, 0.5,0.2, 0.8,0.05, 1,0),
            .easy_skilled = CURVE(-0.7,0.9, -0.3,0.95, 0,1, 0.3,0.95, 0.7,0.9, 1,0.8),
        },
        .pace_lost = CURVE(40,0.9, 80,1), .pace_kept = CURVE(40,0.95, 80,1), .weakest = 0.85,
    },
};

static const Volley SLICE_VOLLEY = {
    .aim = {
        .ease = {
            .speed = CURVE(40,0.1, 60,0, 120,-0.6),
            .height = CURVE(0,-0.4, 100,0, 180,0, 250,0.2),
            .height_skilled = CURVE(0,-0.2, 100,0, 180,0, 250,0.2),
            .time = { CURVE(100,-0.2, 300,-0.4), CURVE(100,0, 400,-0.2), 20, 60 },
            .reflex = -0.4, .tired = CURVE(0,-0.2, 0.2,-0.1, 0.6,0),
        },
        .timing = {
            .hard = CURVE(-1,0.2, -0.2,0.4, -0.05,0.7, 0.05,0.7, 0.2,0.3, 1,0),
            .easy = CURVE(-1,0.5, -0.2,0.7, -0.1,0.7, 0,0.8, 0.2,0.6, 1,0.4),
            .hard_skilled = CURVE(-1,0.2, -0.2,0.5, -0.05,0.7, 0,0.8, 0.05,0.7, 0.2,0.3, 1,0),
            .easy_skilled = CURVE(-1,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.5),
        },
        .talents_most = 0.4,
    },
    .faults = {
        .ease = {
            .speed = CURVE(40,0.2, 60,0, 120,-0.5),
            .height = CURVE(50,-0.2, 100,0, 180,0, 250,0.1),
            .height_skilled = CURVE(50,-0.1, 100,0, 180,0, 250,0.1),
            .time = { CURVE(100,-0.2, 300,-0.4), CURVE(100,0, 500,-0.1), 30, 90 },
            .reflex = -0.4,
        },
        .timing = {
            .hard = CURVE(-0.6,0.1, -0.2,0, 0.2,0, 0.6,0.3),
            .easy = CURVE(-1,0.05, -0.6,0, 0.6,0, 1,0.05),
            .hard_skilled = CURVE(-0.8,0.05, -0.4,0, 0.4,0, 0.8,0.15),
        },
    },
    .power = {
        .ease = {
            .speed = CURVE(40,0.1, 60,0, 120,-0.6),
            .height = CURVE(0,-0.4, 100,0, 180,0, 250,0.1),
            .time = { CURVE(100,-0.2, 300,-0.4), CURVE(100,0, 400,-0.1), 30, 60 },
            .reflex = -0.4,
        },
        .low = CURVE(50,-0.3, 100,-0.1, 110,0),
        .low_skilled = CURVE(50,-0.1, 100,-0.05, 110,0),
        .timing = {
            .hard = CURVE(-1,0.3, -0.6,0.35, -0.2,0.5, -0.1,0.6, 0,0.9, 0.1,0.5, 0.3,0.2, 0.5,0.1, 0.8,0),
            .easy = CURVE(-1,0.85, -0.7,0.9, -0.3,0.95, 0,1, 0.3,0.95, 0.7,0.9, 1,0.8),
            .hard_skilled = CURVE(-1,0.4, -0.6,0.45, -0.2,0.6, -0.1,0.7, 0,1, 0.1,0.6, 0.3,0.3, 0.5,0.2, 0.8,0.1, 1,0),
            .easy_skilled = CURVE(-1,0.85, -0.7,0.9, -0.3,0.95, 0,1, 0.3,0.95, 0.7,0.9, 1,0.8),
        },
        .pace_lost = CURVE(40,0.8, 80,1), .pace_kept = CURVE(40,0.85, 80,1), .weakest = 0.95,
    },
};

static const Volley DROP_VOLLEY = {
    .aim = {
        .ease = {
            .speed = CURVE(60,0.1, 80,0, 120,-0.4),
            .height = CURVE(50,-0.3, 100,0, 180,0, 250,0.1),
            .time = { CURVE(100,-0.3, 300,-0.5), CURVE(100,0, 500,-0.2), 20, 60 },
            .reflex = -0.6, .tired = CURVE(0,-0.2, 0.2,-0.1, 0.6,0),
        },
        .timing = {
            .hard = CURVE(-1,0.2, -0.2,0.4, -0.05,0.5, 0,0.6, 0.05,0.5, 0.2,0.3, 1,0),
            .easy = CURVE(-1,0.5, -0.2,0.6, 0,0.8, 0.2,0.6, 1,0.5),
            .hard_skilled = CURVE(-1,0.3, -0.2,0.5, -0.05,0.8, 0,1, 0.05,0.8, 0.2,0.4, 1,0),
            .easy_skilled = CURVE(-1,0.6, -0.2,0.8, 0,1, 0.2,0.8, 1,0.6),
        },
        .talents_most = 0.3,
    },
    .faults = {
        .ease = {
            .speed = CURVE(40,0.2, 60,0, 80,-0.5),
            .height = CURVE(50,-0.4, 100,0, 180,0, 250,0.1),
            .time = { CURVE(100,-0.2, 300,-0.4), CURVE(100,0, 500,-0.1), 30, 90 },
            .reflex = -0.4,
        },
        .timing = {
            .hard = CURVE(-0.2,0.5, -0.1,0, 0.1,0, 0.2,0.6),
            .easy = CURVE(-0.4,0.2, -0.2,0, 0.2,0, 0.4,0.3),
            .hard_skilled = CURVE(-0.4,0.4, -0.1,0, 0.1,0, 0.4,0.5),
            .easy_skilled = CURVE(-0.6,0.1, -0.4,0, 0.4,0, 0.6,0.2),
        },
    },
    .power = {
        .ease = {
            .speed = CURVE(40,0.2, 50,0, 100,-0.5),
            .height = CURVE(50,-0.2, 100,0, 180,0, 250,0.2),
            .time = { CURVE(100,-0.2, 300,-0.4), CURVE(100,0, 500,-0.1), 20, 60 },
            .reflex = -0.4,
        },
        .timing = {
            .hard = CURVE(-1,0.3, -0.6,0.35, -0.2,0.5, -0.1,0.6, 0,0.9, 0.1,0.5, 0.3,0.2, 0.5,0.1, 0.8,0),
            .easy = CURVE(-1,0.8, -0.7,0.9, -0.3,0.95, 0,1, 0.3,0.95, 0.7,0.9, 1,0.8),
            .hard_skilled = CURVE(-0.6,0.5, -0.2,0.6, -0.1,0.7, 0,1, 0.1,0.6, 0.3,0.4, 0.5,0.25, 1,0),
            .easy_skilled = CURVE(-1,0.8, -0.7,0.9, -0.3,0.95, 0,1, 0.3,0.95, 0.7,0.9, 1,0.8),
        },
        .pace_lost = CURVE(40,0.85, 80,1), .pace_kept = CURVE(40,0.9, 80,1), .weakest = 0.95,
    },
};

// ---- how easy it is ----

static float height_of(const Among *a, const VolleyEase *e)
{
    if (!e->height_skilled.count) return along(&e->height, a->ball->from_y);
    return mix(along(&e->height, a->ball->from_y), along(&e->height_skilled, a->ball->from_y), a->skill[HAS_LOW_VOLLEY_SPECIALIST]);
}

// What the height adds comes early or late in the sum; for one volley it counts twice.
static float ease_of(const Among *a, const VolleyEase *e, float height, float height_late)
{
    const State *me = a->player;
    const float ease = along(&e->speed, me->ball.speed_at_contact)
        + height
        + 0.8f
        + time_left(a, &e->time)
        + (a->mark[CLIP_IS_REFLEX] ? e->reflex : 0.0f)
        + along(&e->tired, me->tired.vigor)
        + height_late;
    return as_share(ease);
}

static float usual_ease(const Among *a, const VolleyEase *e) { return ease_of(a, e, height_of(a, e), 0.0f); }

// ---- aim ----

static void aims(const Among *a, ShotMade *made, const Volley *v, float ease, float talents)
{
    const State *me = a->player;
    const float timing = mistimed(a, ease, &v->aim.timing, me->rating.volley);
    const float quality = mix(me->aim.least, me->aim.most, as_share(timing + curve(talents, 0,0, v->aim.talents_most,v->aim.talents_most)));
    made->grade = in_steps(as_share(quality), USUAL_STEPS);
    made->falls_short = 0.0f;
}

static float artist_talents(const Among *a)
{
    return (a->player->ball.is_first_volley * a->skill[HAS_AMAZING1ST_VOLLEY] * 0.15f) + (a->skill[HAS_VOLLEY_SHOTS_ARTIST] * 0.1f);
}

void aim_volley_power(const Among *a, ShotMade *made)
{
    const VolleyEase *e = &POWER_VOLLEY.aim.ease;
    const float talents = (a->player->ball.is_first_volley * a->skill[HAS_AMAZING1ST_VOLLEY] * 0.15f) + (a->skill[HAS_BRUTAL_VOLLEY] * 0.15f);
    aims(a, made, &POWER_VOLLEY, ease_of(a, e, 0.0f, height_of(a, e)), talents);
}

void aim_volley_standard(const Among *a, ShotMade *made) { aims(a, made, &STANDARD_VOLLEY, usual_ease(a, &STANDARD_VOLLEY.aim.ease), artist_talents(a)); }
void aim_volley_slice(const Among *a, ShotMade *made) { aims(a, made, &SLICE_VOLLEY, usual_ease(a, &SLICE_VOLLEY.aim.ease), artist_talents(a)); }
void aim_volley_drop(const Among *a, ShotMade *made) { aims(a, made, &DROP_VOLLEY, usual_ease(a, &DROP_VOLLEY.aim.ease), artist_talents(a)); }

// ---- the net ----

// chance: for a ball below the net or far from it.
static void may_net(const Among *a, ShotMade *made, float chance)
{
    const float low_or_far = as_share(
        curve(a->ball->from_y, 0,1, 100,1, 100,0, 110,0)
        + curve(a->ball->from_x, -200,1, -150,1, -150,0, 150,0, 150,1, 200,1));
    made->net_chance = error_between(a, chance * low_or_far);
}

void net_volley_power(const Among *a, ShotMade *made)
{
    may_net(a, made, curve(a->ball->from_y, 50,0.5, 100,0.3, 180,0) + curve(a->player->room.shallow, 0,0, 1,0.1));
}

void net_volley_standard(const Among *a, ShotMade *made)
{
    may_net(a, made, curve(a->ball->from_y, 50,0.4, 100,0.2, 180,0) * a->player->room.shallow);
}

void net_volley_soft(const Among *a, ShotMade *made)
{
    may_net(a, made, curve(a->ball->from_y, 50,0.3, 100,0.1, 180,0) + curve(a->player->ball.speed_at_contact, 40,0, 80,0.3));
}

// ---- faults ----

static void errs(const Among *a, ShotMade *made, const Volley *v, float ease, float talent)
{
    const State *me = a->player;
    const float mistake = curve(me->ball.is_first_volley * a->skill[HAS_AMAZING1ST_VOLLEY], 0,1, 1,0)
        * mistimed(a, ease, &v->faults.timing, me->rating.volley);
    const float error = error_between(a, as_share(mistake - (talent * 0.2f)));
    const float from = v->faults.out_from;
    made->beyond = error;
    made->out_chance = from == 0.0f ? error : curve(error, 0,0, from,0, from,from, 1,1);
}

void faults_volley_power(const Among *a, ShotMade *made)
{
    errs(a, made, &POWER_VOLLEY, usual_ease(a, &POWER_VOLLEY.faults.ease), a->player->ball.is_first_volley * a->skill[HAS_BRUTAL_VOLLEY]);
}

void faults_volley_standard(const Among *a, ShotMade *made)
{
    const VolleyEase *e = &STANDARD_VOLLEY.faults.ease;
    errs(a, made, &STANDARD_VOLLEY, ease_of(a, e, along(&e->height, a->ball->from_y), height_of(a, e)), a->skill[HAS_VOLLEY_SHOTS_ARTIST]);
}

void faults_volley_slice(const Among *a, ShotMade *made) { errs(a, made, &SLICE_VOLLEY, usual_ease(a, &SLICE_VOLLEY.faults.ease), a->skill[HAS_VOLLEY_SHOTS_ARTIST]); }
void faults_volley_drop(const Among *a, ShotMade *made) { errs(a, made, &DROP_VOLLEY, usual_ease(a, &DROP_VOLLEY.faults.ease), a->skill[HAS_VOLLEY_SHOTS_ARTIST]); }

// ---- power ----

static void hits(const Among *a, ShotMade *made, const Volley *v)
{
    const State *me = a->player;
    const float low = mix(
        along(&v->power.low, a->ball->from_y),
        along(&v->power.low_skilled, a->ball->from_y),
        (a->skill[HAS_LOW_VOLLEY_SPECIALIST] * 0.5f) + curve(me->rating.volley, 0,0, 1,0.5));
    const float pace = mix(
        along(&v->power.pace_lost, me->ball.speed_at_contact),
        along(&v->power.pace_kept, me->ball.speed_at_contact),
        curve(me->shot.power_worth, 0.25,0, 0.75,1));
    const float quality = mistimed(a, usual_ease(a, &v->power.ease), &v->power.timing, me->rating.volley)
        * pace
        * curve(me->rating.volley, 0,v->power.weakest, 1,1);
    made->power = power_between(a, 1.0f, as_share(low + quality));
}

void power_volley_power(const Among *a, ShotMade *made) { hits(a, made, &POWER_VOLLEY); }
void power_volley_standard(const Among *a, ShotMade *made) { hits(a, made, &STANDARD_VOLLEY); }
void power_volley_slice(const Among *a, ShotMade *made) { hits(a, made, &SLICE_VOLLEY); }
void power_volley_drop(const Among *a, ShotMade *made) { hits(a, made, &DROP_VOLLEY); }

// ---- the smash ----

void aim_smash(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float charge = curve(me->press.held, 0.2,0, 0.45,0.3, 0.65,0.6, 1,1);
    const float slow_and_low = curve(me->ball.speed, -0.2,1, 0,0) * curve(a->ball->from_y, 0,1, 50,0.8, 80,0);
    const float ease = as_share(
        curve(me->meets.skill, 0,0, 1,0.4)
        + curve(me->shot.difficulty, 0,0, 1,0.8)
        + curve(mix(0.0f, slow_and_low, charge), 0,0, 1,0.4));
    const float uncharged = mix(
        curve(me->timing.at, -1,0, -0.6,0.2, -0.1,0.7, 0,1, 0.1,0.7, 0.6,0.2, 1,0),
        curve(me->timing.at, -1,0, -0.7,0.5, -0.3,0.8, 0,1, 0.3,0.8, 0.7,0.5, 1,0),
        ease);
    const float charged = mix(
        curve(me->timing.at, -1,0, -0.5,0.2, -0.1,0.6, 0,1, 0.1,0.6, 0.5,0.2, 1,0),
        curve(me->timing.at, -1,0, -0.6,0.5, -0.3,0.7, 0,1, 0.3,0.7, 0.6,0.5, 1,0),
        ease);
    const float quality = as_share(mix(uncharged, charged, charge));
    made->grade = mix(
        curve(quality, 0.3,0.3, 1,1),
        as_share(quality),
        curve(me->ball.stick_burst, -0.3,1, 0,0, 0.3,1));
}

void net_smash(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float mistake = curve(me->timing.at, -0.8,0.2, -0.4,0, 0.4,0, 0.8,0.2);
    made->net_chance = error_between(a, mistake * steadier(a, &MUCH_STEADIER));
}

void faults_smash(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float mistake = curve(me->timing.at, -0.8,0.05, -0.4,0, 0.4,0, 0.8,0.05);
    const float error = error_between(a, mistake * steadier(a, &MUCH_STEADIER));
    made->out_chance = error;
    made->beyond = along(&BEYOND_SOON, error);
}
