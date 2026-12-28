// The returns of a serve.
// The three returns share one reckoning; a table per return says what differs. The numbers are the original's; change them as you like.
#include "shots.h"

// How easy the return is, from 0 to 1.
typedef struct ReturnEase {
    Curve height, speed;
    TimeLeft time;
    float fast_far, fast_near; // what a fast serve adds when taken far behind the line, and inside it
    float shallow;             // what a short return costs
} ReturnEase;

typedef struct Return {
    struct {
        ReturnEase ease;
        BySkill timing;
    } aim;
    struct {
        ReturnEase ease;
        BySkill timing;
    } faults;
    struct {
        ReturnEase ease;
        BySkill timing;
        float late_in_the_game; // the most the talent for long games adds
        const Counter *counter;
    } power;
} Return;

static const Counter SERVE_COUNTER = {
    .timing = CURVE(-1,0, -0.2,0.2, 0,1, 0.2,0.2, 1,0),
    .timing_skilled = CURVE(-1,0, -0.3,0.3, -0.1,1, 0.1,1, 0.3,0.3, 1,0),
    .pace_lost = CURVE(60,0.85, 100,0.95),
    .pace_kept = CURVE(60,0.9, 100,1),
};

static const Return FLAT_RETURN = {
    .aim = {
        .ease = {
            .height = CURVE(150,0, 165,-0.3), .speed = CURVE(50,0.2, 60,0, 100,-0.2),
            .time = { CURVE(50,-0.3, 150,-0.2, 350,-0.8), CURVE(150,0, 350,-0.2), 40, 80 },
            .fast_far = 0.2, .fast_near = -0.2,
        },
        .timing = {
            .hard = CURVE(-1,0.1, -0.3,0.2, -0.1,0.4, 0,1, 0.1,0.4, 0.3,0.2, 0.8,0.1, 1,0),
            .easy = CURVE(-1,0.2, -0.3,0.3, -0.1,0.5, 0,1, 0.1,0.5, 0.3,0.3, 0.8,0.2, 1,0),
            .hard_skilled = CURVE(-1,0.5, -0.3,0.6, -0.1,0.7, 0,1, 0.1,0.7, 0.3,0.5, 0.8,0.4, 1,0.3),
            .easy_skilled = CURVE(-1,0.6, -0.3,0.7, -0.1,0.8, 0,1, 0.1,0.8, 0.3,0.6, 0.8,0.5, 1,0.4),
        },
    },
    .faults = {
        .ease = {
            .height = CURVE(180,0, 250,-0.2), .speed = CURVE(50,0.2, 60,0, 100,-0.1),
            .time = { CURVE(50,-0.1, 150,-0.2, 350,-1), CURVE(150,0, 350,-0.1), 40, 80 },
            .fast_far = 0.2, .fast_near = -0.6,
        },
        .timing = {
            .hard = CURVE(-1,0.4, -0.6,0.2, -0.1,0, 0.1,0, 0.8,0.2, 1,0.4),
            .hard_skilled = CURVE(-1,0.3, -0.6,0.15, -0.1,0, 0.1,0, 0.8,0.15, 1,0.3),
        },
    },
    .power = {
        .ease = {
            .height = CURVE(150,0, 165,-0.2), .speed = CURVE(50,0.2, 60,0, 120,-0.4),
            .time = { CURVE(50,-0.2, 250,-0.4, 350,-1), CURVE(150,0, 350,-0.2), 40, 80 },
            .fast_far = 0.4, .fast_near = -0.4,
        },
        .timing = {
            .hard = CURVE(-0.6,0.4, -0.2,0.5, -0.1,0.6, 0,0.8, 0.1,0.6, 0.2,0.5, 0.8,0.4, 1,0.2),
            .easy = CURVE(-0.6,0.5, -0.2,0.6, 0,0.9, 0.2,0.6, 0.8,0.5, 1,0.4),
            .hard_skilled = CURVE(-0.6,0.6, -0.2,0.65, -0.1,0.7, 0,0.9, 0.1,0.7, 0.2,0.65, 0.8,0.6, 1,0.3),
            .easy_skilled = CURVE(-0.6,0.7, -0.2,0.8, 0,1, 0.2,0.8, 0.8,0.7, 1,0.6),
        },
        .late_in_the_game = 0.05, .counter = &SERVE_COUNTER,
    },
};

static const Return TOPSPIN_RETURN = {
    .aim = {
        .ease = {
            .height = CURVE(150,0, 165,-0.6), .speed = CURVE(50,0.2, 60,0, 100,-0.1),
            .time = { CURVE(50,0, 250,-0.4), CURVE(150,0, 350,-0.2), 40, 80 },
            .fast_far = 0.2, .fast_near = -0.2,
        },
        .timing = {
            .hard = CURVE(-1,0.4, -0.3,0.5, -0.1,0.6, 0,1, 0.1,0.6, 0.3,0.5, 0.8,0.4, 1,0.2),
            .easy = CURVE(-1,0.5, -0.3,0.6, -0.1,0.7, 0,1, 0.1,0.7, 0.3,0.6, 0.8,0.5, 1,0.4),
            .hard_skilled = CURVE(-1,0.5, -0.3,0.6, -0.1,0.7, 0,1, 0.1,0.7, 0.3,0.6, 0.8,0.5, 1,0.3),
            .easy_skilled = CURVE(-1,0.7, -0.3,0.8, -0.1,0.9, 0,1, 0.1,0.9, 0.3,0.8, 0.8,0.7, 1,0.6),
        },
    },
    .faults = {
        .ease = {
            .height = CURVE(180,0, 250,-0.1), .speed = CURVE(50,0.2, 60,0, 100,-0.1),
            .time = { .hurried = CURVE(50,-0.1, 150,-0.05, 250,-0.2, 350,-0.4), .from = 40, .to = 80 },
            .fast_far = 0.2, .fast_near = -0.6, .shallow = -0.2,
        },
        .timing = {
            .hard = CURVE(-1,0.2, -0.2,0, 0.2,0, 0.8,0.15, 1,0.3),
            .hard_skilled = CURVE(-1,0.1, -0.2,0, 0.2,0, 0.8,0.1, 1,0.2),
        },
    },
    .power = {
        .ease = {
            .height = CURVE(150,0, 165,-0.2), .speed = CURVE(50,0.2, 60,0, 120,-0.4),
            .time = { CURVE(50,-0.2, 250,-0.4), CURVE(150,0, 350,-0.2), 40, 80 },
            .fast_far = 0.4, .fast_near = -0.4,
        },
        .timing = {
            .hard = CURVE(-0.6,0.4, -0.2,0.5, 0,0.9, 0.2,0.5, 0.8,0.4, 1,0.3),
            .easy = CURVE(-0.6,0.5, -0.2,0.6, 0,0.9, 0.2,0.6, 0.8,0.5, 1,0.4),
            .hard_skilled = CURVE(-0.6,0.5, -0.2,0.6, -0.1,0.7, 0,0.9, 0.1,0.7, 0.2,0.6, 0.8,0.5, 1,0.4),
            .easy_skilled = CURVE(-0.6,0.6, -0.2,0.7, 0,1, 0.2,0.7, 0.8,0.6, 1,0.5),
        },
        .late_in_the_game = 0.1,
    },
};

static const Return SLICE_RETURN = {
    .aim = {
        .ease = {
            .height = CURVE(150,0, 165,-0.5), .speed = CURVE(50,0.2, 60,0, 100,-0.1),
            .time = { CURVE(50,0, 250,-0.4), CURVE(150,0, 350,-0.2), 40, 70 },
            .fast_far = 0.4, .fast_near = -0.4,
        },
        .timing = {
            .hard = CURVE(-1,0.4, -0.3,0.5, -0.1,0.6, 0,1, 0.1,0.6, 0.3,0.4, 0.8,0.3, 1,0.1),
            .easy = CURVE(-1,0.5, -0.3,0.6, -0.1,0.7, 0,1, 0.1,0.7, 0.3,0.5, 0.8,0.4, 1,0.2),
            .hard_skilled = CURVE(-1,0.6, -0.3,0.7, -0.1,0.8, 0,1, 0.1,0.8, 0.3,0.6, 0.8,0.5, 1,0.3),
            .easy_skilled = CURVE(-1,0.7, -0.3,0.8, -0.1,0.9, 0,1, 0.3,0.7, 0.8,0.6, 1,0.4),
        },
    },
    .faults = {
        .ease = {
            .height = CURVE(180,0, 250,-0.1), .speed = CURVE(50,0.2, 60,0, 100,-0.1),
            .time = { .hurried = CURVE(50,-0.1, 150,-0.05, 250,-0.2, 350,-0.4), .from = 40, .to = 80 },
            .fast_far = 0.2, .fast_near = -0.6,
        },
        .timing = {
            .hard = CURVE(-1,0.05, -0.6,0, 0.6,0, 1,0.05),
            .hard_skilled = CURVE(-1,0.1, -0.6,0, 0.6,0, 1,0.1),
        },
    },
    .power = {
        .ease = {
            .height = CURVE(150,0, 165,-0.1), .speed = CURVE(50,0.2, 60,0, 120,-0.4),
            .time = { CURVE(50,0, 250,-0.2, 350,-0.4), CURVE(150,0, 350,-0.2), 40, 80 },
            .fast_far = 0.4, .fast_near = -0.4,
        },
        .timing = {
            .hard = CURVE(-0.8,0.5, -0.4,0.6, -0.2,0.7, 0,0.9, 0.2,0.7, 0.4,0.6, 0.8,0.5, 1,0.4),
            .easy = CURVE(-0.6,0.6, -0.2,0.7, 0,0.9, 0.2,0.7, 0.8,0.6, 1,0.5),
            .hard_skilled = CURVE(-0.8,0.6, -0.4,0.7, -0.2,0.8, 0,1, 0.2,0.8, 0.4,0.7, 0.8,0.6, 1,0.5),
            .easy_skilled = CURVE(-0.6,0.8, -0.2,0.85, 0,1, 0.2,0.85, 0.8,0.8, 1,0.7),
        },
        .late_in_the_game = 0.1,
    },
};

static float fast_ball(const Among *a) { return curve(a->player->ball.speed_at_contact, 60,0, 100,1); }

// Not yet kept between 0 and 1.
static float ease_of(const Among *a, const ReturnEase *e)
{
    const State *me = a->player;
    const float by_place = curve(a->ball->from_x,
        -1500,e->fast_far, -1300,0, -1200,0, -1000,e->fast_near, 1000,e->fast_near, 1200,0, 1300,0, 1500,e->fast_far);
    return along(&e->height, a->ball->from_y)
        + along(&e->speed, me->ball.speed_at_contact)
        + 0.8f
        + time_left(a, &e->time)
        + (fast_ball(a) * by_place)
        + curve(me->room.shallow, 0,0, 1,e->shallow);
}

static float late_in_the_game(const Among *a, float most)
{
    return a->skill[HAS_DIESEL_RETURNER] * curve(a->player->match.points_in_game, 1,0, 5,most);
}

static void aims(const Among *a, ShotMade *made, const Return *r)
{
    const State *me = a->player;
    const float ease = as_share(ease_of(a, &r->aim.ease));
    const float quality = as_share(late_in_the_game(a, 0.1f) + mistimed(a, ease, &r->aim.timing, me->rating.receiving));
    made->grade = in_steps(quality, USUAL_STEPS);
    made->falls_short = mix(
        curve(me->aim.spread, 0,300, 0.25,200, 1,0),
        curve(me->aim.spread, 0,100, 1,0),
        curve(quality, 0,0, 0.6,0.2, 1,1));
}

static void errs(const Among *a, ShotMade *made, const Return *r)
{
    const State *me = a->player;
    const float ease = curve(ease_of(a, &r->faults.ease), 0,0, 0.5,0.8, 1,1);
    const float taken_early = curve(a->ball->from_x, -1100,0, -1000,0.5, 1000,0.5, 1100,0) * fast_ball(a);
    const float error = as_share(mistimed(a, ease, &r->faults.timing, me->rating.receiving) + taken_early);
    made->out_chance = error;
    made->beyond = error;
}

static void hits(const Among *a, ShotMade *made, const Return *r)
{
    const State *me = a->player;
    const float ease = as_share(ease_of(a, &r->power.ease));
    const float timing = mistimed(a, ease, &r->power.timing, me->rating.receiving);
    const float quality = as_share(timing + late_in_the_game(a, r->power.late_in_the_game));
    const float pace = r->power.counter ? counters(a, r->power.counter, a->skill[HAS_RETURN_SERVE_COUNTER]) : 1.0f;
    const float strength = curve((me->rating.power * 0.2f) + (0.8f * me->rating.receiving), 0,0.8, 1,1);
    made->power = power_between(a, strength * quality, pace);
}

void aim_return_flat(const Among *a, ShotMade *made) { aims(a, made, &FLAT_RETURN); }
void aim_return_topspin(const Among *a, ShotMade *made) { aims(a, made, &TOPSPIN_RETURN); }
void aim_return_slice(const Among *a, ShotMade *made) { aims(a, made, &SLICE_RETURN); }
void faults_return_flat(const Among *a, ShotMade *made) { errs(a, made, &FLAT_RETURN); }
void faults_return_topspin(const Among *a, ShotMade *made) { errs(a, made, &TOPSPIN_RETURN); }
void faults_return_slice(const Among *a, ShotMade *made) { errs(a, made, &SLICE_RETURN); }
void power_return_flat(const Among *a, ShotMade *made) { hits(a, made, &FLAT_RETURN); }
void power_return_topspin(const Among *a, ShotMade *made) { hits(a, made, &TOPSPIN_RETURN); }
void power_return_slice(const Among *a, ShotMade *made) { hits(a, made, &SLICE_RETURN); }

static const TimeLeft NET_TIME_FLAT = { CURVE(50,0.1, 150,0.05, 250,0.2, 350,0.4), CURVE(150,0, 350,0.2), 40, 80 };
static const TimeLeft NET_TIME_SPIN = { CURVE(150,0.1, 350,0.3), CURVE(150,0, 350,0.2), 40, 70 };

static float netted(const Among *a, const TimeLeft *t) { return curve(a->player->ball.speed_at_contact, 60,0, 100,0.4) + time_left(a, t); }

void net_return_flat(const Among *a, ShotMade *made) { made->net_chance = netted(a, &NET_TIME_FLAT); }
void net_return_spin(const Among *a, ShotMade *made) { made->net_chance = netted(a, &NET_TIME_SPIN); }
