// What the game reckons about a player: how fast and how lively, where to wait, which place to hit from, how well a swing is timed.
// Every one looks at the records in Among and answers; it changes nothing. The numbers are the original's; change them as you like.
#include "rules.h"

float rule_score_place(float distance, float speed) // to run
{
    return mix(
        curve(speed, 0,1, 1.5,0.95, 5,0.2, 50,0),
        curve(speed, 0,0.9, 1.5,0.85, 5,0.1, 50,0),
        curve(distance, 0,0, 1000,0.9, 2000,1));
}

static float likes_it_rising(const PlaceFacts *at)
{
    return curve(at->height, 0,0.3, 30,0.4, 80,0.8, 120,1, 180,1, 250,0.8)
        * curve(at->speed, 40,1, 60,0.8, 100,0)
        * curve(at->ticks_flown, 10,0, 20,1);
}

static float likes_it_falling(const PlaceFacts *at)
{
    return curve(at->ticks_to_bounce, 0,0.8, 5,1)
        * curve(at->speed, 40,1, 60,0.5, 100,0)
        * curve(at->height, 0,0.4, 30,0.6, 80,0.8, 120,1, 180,1, 250,0.8)
        * curve(at->ticks_flown, 10,0.5, 20,1);
}

static float likes_it_after_the_bounce(const PlaceFacts *at)
{
    return curve(at->ticks_after_bounce, 0,0.6, 10,0.8, 15,1)
        * curve(at->height, 0,0.2, 30,0.5, 80,0.8, 120,1, 180,0.9, 250,0.8)
        * curve(at->speed, 30,1, 80,0)
        * curve(at->first, -0.2,0.8, 0,1, 0.2,0.8);
}

static float likes_it_dropping_again(const PlaceFacts *at)
{
    return curve(at->height, 0,0.2, 30,0.6, 80,1, 120,1, 180,0.9, 250,0.8)
        * curve(at->speed, 30,1, 80,0)
        * curve(at->ticks_to_bounce, 0,0.8, 5,1)
        * curve(at->first, -0.2,0.8, 0,1, 0.2,0.8);
}

const LikesPlace LIKES_PLACE[PHASES] = {
    [RISING] = likes_it_rising,
    [FALLING] = likes_it_falling,
    [RISING_AGAIN] = likes_it_after_the_bounce,
    [LAST_FALL] = likes_it_dropping_again,
};

bool rule_is_volley_zone(const Among *a) { return fabsf(a->player->place.x) < 600.0f; }

// A swing that may miss does so against a fast ball, when badly timed.
float rule_racket_reach(const Among *a)
{
    const State *me = a->player;
    const float at = me->timing.at;
    const float fast_ball = curve(me->ball.speed_at_contact, 40,0, 50,0, 50,1, 60,1);
    const float when_tired = a->mark[CLIP_MISSES_WHEN_TIRED]
        * curve(me->tired.vigor, 0.2,1, 0.5,0)
        * curve(me->aim.spread, 0,300, 0.6,400, 0.6,5000, 1,5000)
        * fast_ball;
    const float ease = as_share(
        curve(me->ball.speed_at_contact, 50,0, 60,-0.5)
        + curve(me->meets.skill, 0,-0.5, 1,0)
        + curve(me->shot.power_worth, 0.25,-0.5, 0.5,-0.3, 0.75,0)
        + 1.0f
        + curve(me->tired.vigor, 0,-0.3, 0.2,-0.2, 0.5,0));
    const float by_timing = mix(
        curve(at, -0.4,800, -0.15,1600, 0.15,1600, 0.4,800),
        curve(at, -0.4,2200, -0.1,2600, -0.1,0, 0.1,0, 0.1,2600, 0.4,2200),
        ease);
    const float when_mistimed = a->mark[CLIP_MISSES_WHEN_MISTIMED] * by_timing * curve(me->aim.spread, 0,1, 0.75,1, 0.75,0, 1,0) * fast_ball;
    const float badly_timed = curve(at, -1,1, -0.15,1, -0.15,0, 0.15,0, 0.15,1, 1,1);
    return curve((when_tired + when_mistimed) * badly_timed, 0,5000, 1,1, 5000,5000);
}

Liveliness rule_liveliness(const Among *a, float vigor)
{
    const State *me = a->player;
    const float in_a_hurry = curve(me->rating.receiving, 0,0, 0.6,0.4, 1,1)
        * curve(me->emergency, 0,0, 1,0.4)
        * curve(vigor, 0,0, 0.01,0, 0.01,1, 1,1);
    const float time_left = as_share(curve(me->swing.ticks_to_ball, 60,1, 90,0) * curve(me->swing.ticks_abreast, 500,1, 600,0));
    Liveliness l;
    l.vigor = as_share(curve(vigor, 0,-0.4, 0.2,-0.2, 1,0) + curve(me->rating.speed, 0,0.4, 1,1) + in_a_hurry);
    l.liveliness = as_share(curve(me->rating.speed, 0,0.6, 1,1) + curve(vigor, 0,-0.6, 0.2,-0.2, 1,0) + in_a_hurry)
        + time_left;
    return l;
}

float rule_tired_run(const Among *a, float far, float dice) // far: to go, cm; dice: 0 to 1
{
    const State *me = a->player;
    const float receiving = me->rating.receiving;
    const float usual = mix(curve(me->tired.vigor, 0.4,0.5, 1,0.6), curve(me->tired.vigor, 0.2,0.5, 1,0.6), receiving);
    const float gives_up_far_balls = curve(dice, 0,1, 0.4,1, 0.4,0, 1,0)
        * mix(curve(me->tired.vigor, 0,-0.5, 0.3,0), curve(me->tired.vigor, 0,-0.3, 0.2,0), receiving)
        * curve(far, 0,0, 300,0, 300,1, 400,1);
    const float stood_still = mix(
        curve(me->wait.ticks_in_place, 10,0, 15,0.1),
        curve(me->wait.ticks_in_place, 10,0, 15,0.3),
        receiving);
    return as_share(
        usual
        + curve(me->run.ticks_running, 20,1, 25,0)
        + gives_up_far_balls
        + curve(far, 0,1, 300,1, 300,0, 350,0)
        + stood_still);
}

float rule_ease_of_run(const Among *a)
{
    const State *me = a->player;
    return curve(curve(me->tired.vigor, 0,-0.6, 0.2,-0.2, 1,0) + curve(me->rating.speed, 0,0.6, 1,1), 0,0.7, 1,1);
}

float rule_emergency_at_first(const Among *a)
{
    const State *me = a->player;
    return curve(me->run.least_pace, 5,0, 8,1);
}

float rule_difficulty(float ran, float ran_at, float comfort) // m, m/s, 0 to 1
{
    const float on_the_run = mix(curve(ran_at, 2,1, 6,0.6), curve(ran_at, 2,1, 6,0.2), curve(ran, 2,0, 6,1));
    return curve(curve(comfort, 0,0.5, 1,0) + curve(on_the_run, 0,1, 1,0), 0,1, 1,0);
}

float rule_trouble(float ease) { return curve(ease, 0,1, 1,0); } // for one who gets to the ball as easily as this

float rule_judge_place(const Judged *place)
{
    const float height = curve(place->height, 0,0, 80,0.2, 100,0.8, 120,1, 180,0.6, 250,0) * 0.3f;
    return height + (as_share(place->suits) * 0.7f);
}

float rule_judge_volley(const Judged *place)
{
    const float height = curve(place->height, 0,0, 80,0.2, 120,0.6, 150,1, 200,0.6, 250,0.4) * 0.3f;
    return height + (place->suits * 0.7f);
}

float rule_judge_place_jogging(const Judged *place)
{
    return curve(place->height - mix(30.0f, 50.0f, curve(place->highest, 50,0, 150,1)),
        -150,0, -20,0.3, 0,1, 20,0.2, 100,0);
}

StopsFor rule_hold(const Among *a)
{
    const State *me = a->player;
    const float usual = curve(me->rating.receiving, 0,20, 1,40);
    return (StopsFor){
        .lasts = mix(curve(me->rating.receiving, 0,10, 1,30), usual, curve(me->tired.vigor, 0,0, 0.2,0.5, 0.7,1)),
        .starts_within = mix(usual, curve(me->rating.receiving, 0,30, 1,50), me->tired.vigor),
    };
}

float rule_own_pace(const Among *a)
{
    const State *me = a->player;
    return curve(me->tired.vigor, 0,6, 1,8);
}

float rule_net_reach(const Among *a)
{
    const State *me = a->player;
    return mix(
        curve(me->swing.ticks_to_ball, 25,175, 35,275, 50,400, 75,650, 90,1200),
        curve(me->swing.ticks_to_ball, 25,175, 35,375, 50,600, 75,800, 90,1200),
        me->rating.volley);
}

bool rule_is_perfect(const Among *a) { return a->player->timing.at >= -0.1f && a->player->timing.at < 0.1f; }

bool rule_is_good_volley(const Among *a) // not too late, or with time and skill enough
{
    const State *me = a->player;
    const float enough = curve(me->swing.ticks_to_ball, 30,0, 60,1) + curve(me->meets.skill, 0,0, 1,0.8);
    return me->timing.at < 0.2f || curve(enough, 0,0, 0.8,1) > 0.5f;
}

bool rule_has_time_to_volley(const Among *a)
{
    const State *me = a->player;
    return me->swing.ticks_to_ball >= curve(me->meets.skill, 0.2,60, 0.8,40, 1,25);
}

// A ball right beside him: is it time to swing without being asked to?
bool rule_must_volley_now(const Among *a)
{
    const State *me = a->player;
    return me->swing.ticks_abreast < curve(me->meets.skill, 0,175, 1,250) && me->swing.ticks_to_ball < 40.0f;
}

bool rule_must_swing_now(const Among *a)
{
    const State *me = a->player;
    return me->swing.ticks_abreast < curve(me->meets.skill, 0,150, 1,400);
}

bool rule_must_return_now(const Among *a)
{
    const State *me = a->player;
    return me->swing.ticks_abreast < curve(me->rating.receiving, 0,200, 1,400);
}

bool rule_has_time_to_swing(const Among *a) // and hardly has to run
{
    const State *me = a->player;
    return at_most(me->side.needs[1], me->side.needs[0]) < 5.0f && me->swing.ticks_to_ball >= 60.0f;
}

bool rule_hits_frame(const Among *a)
{
    const State *me = a->player;
    const float ticks = me->swing.ticks_to_ball;
    const float hurried = mix(curve(ticks, 30,1, 60,0.5, 70,0), curve(ticks, 30,0.8, 60,0.4, 70,0), me->tired.vigor);
    const float chance = mix(curve(hurried, 0,0, 1,0.4), curve(hurried, 0,0, 1,0.2), me->meets.skill);
    return me->swing.off_frame_dice < chance && (ticks < -0.15f || ticks >= 0.15f);
}

float rule_let_chance(float above_net) { return curve(above_net, 40,0.02, 60,0); } // cm

Cord rule_net_cord(float luck) // 0 to 1
{
    return (Cord){
        curve(luck, 0,10, 0.3,10, 0.3,25, 0.6,25, 0.6,45, 1,45),
        curve(luck, 0,-2, 1,2),
        curve(luck, 0,0.3, 0.3,0.3, 0.3,0.5, 0.6,0.5, 0.6,0.7, 1,0.7),
        0.8f,
    };
}

// How the end of a point moves him. Nobody is overjoyed or furious in the first ten points.
static bool is_warm(const State *me) { return me->end.points_played >= 10.0f; }

bool rule_react_joy(const Among *a)
{
    const State *me = a->player;
    const bool thrilling = me->end.thrill >= 0.7f, very = me->end.thrill >= 0.85f;
    return is_warm(me) && ((hits_in_rally(a) >= 15.0f && thrilling) || (me->end.by_miss && (very || (me->end.is_critical && thrilling))));
}

bool rule_react_content(const Among *a)
{
    const State *me = a->player;
    return hits_in_rally(a) >= 20.0f || me->end.is_critical || me->end.thrill >= 0.85f;
}

bool rule_react_rage(const Among *a)
{
    const State *me = a->player;
    return is_warm(me)
        && (hits_in_rally(a) >= 10.0f || me->end.thrill >= 0.7f || me->end.was_careless || (me->end.double_faulted && me->end.is_critical));
}

bool rule_react_annoyed(const Among *a)
{
    const State *me = a->player;
    return me->end.is_critical || (hits_in_rally(a) >= 10.0f && me->end.thrill >= 0.85f);
}

// How good a stroke of each grade may turn out, by the dice: without and with skill.
typedef struct Turnout {
    float below; // the grade
    Curve by_dice, by_dice_skilled;
} Turnout;

static const Turnout TURNOUTS[] = {
    { 0.3, CURVE(0,0, 0.6,0.2, 0.95,0.4, 1,0.6), CURVE(0,0, 0.6,0.2, 0.95,0.4, 1,0.7) },
    { 0.5, CURVE(0,0.25, 0.4,0.45, 0.9,0.55, 1,0.7), CURVE(0,0.3, 0.4,0.5, 0.9,0.6, 1,0.8) },
    { 0.7, CURVE(0,0.45, 0.3,0.5, 0.6,0.6, 0.95,0.65, 1,0.8), CURVE(0,0.5, 0.3,0.6, 0.8,0.7, 0.95,0.8, 1,0.85) },
    { 0.9, CURVE(0,0.5, 0.4,0.6, 0.8,0.65, 0.975,0.7, 1,0.9), CURVE(0,0.5, 0.2,0.6, 0.6,0.7, 0.95,0.8, 1,0.9) },
    { 5000, CURVE(0,0.65, 0.6,0.7, 0.95,0.85, 0.975,0.9, 1,1), CURVE(0,0.65, 0.8,0.85, 0.9,0.9, 1,1) },
};
enum { GOOD = 3, BEST = 4 };

static int grade_of(const State *me)
{
    int grade = 0;
    while (grade < BEST && me->made.grade >= TURNOUTS[grade].below) ++grade;
    return grade;
}

static float turns_out(const State *me, int grade)
{
    const Turnout *t = &TURNOUTS[grade];
    return mix(along(&t->by_dice, me->shot.dice), along(&t->by_dice_skilled, me->shot.dice), me->meets.skill);
}

float rule_computer_strike_quality(const Among *a)
{
    const State *me = a->player;
    return as_share(turns_out(me, grade_of(me)));
}

// The person at the pad gets more for good timing, in the two best grades.
float rule_strike_quality(const Among *a)
{
    const State *me = a->player;
    const int grade = grade_of(me);
    const float usual = curve(me->timing.at, -0.3,0, 0,0.1, 0.2,0);
    float timing = 0.0f;
    if (grade == GOOD) timing = mix(curve(me->timing.at, -0.3,0, 0,0.05, 0.2,0), usual, me->meets.skill);
    if (grade == BEST) timing = mix(usual, curve(me->timing.at, -0.3,0, 0,0.15, 0.2,0), me->meets.skill);
    return as_share(turns_out(me, grade) + timing);
}

WaitPlaces rule_where_to_wait(const Among *a)
{
    const float other_meets = a->opponent->outlook.own.z;
    return (WaitPlaces){
        .at_net = { 300.0f, 0, curve(other_meets, -600,-100, 600,100) },
        .at_baseline = { 1300.0f, 0, curve(other_meets, -600,50, 600,-50) },
    };
}

float rule_emergency(const Among *a)
{
    const State *me = a->player;
    return curve(me->wait.ticks_until_past, 50,1, 75,0);
}

float rule_legs_speed(const Among *a)
{
    const State *me = a->player;
    const float fresh = mix(curve(me->tired.vigor, 0,0, 0.2,0.25), curve(me->tired.vigor, 0,0.25, 0.2,0.5), me->rating.speed);
    const float near_the_net = mix(
        curve(me->place.x, -800,0, -600,0.5, 600,0.5, 800,0),
        curve(me->place.x, -800,0, -600,1, 600,1, 800,0),
        me->rating.volley);
    const float out_of_place = as_share(
        curve(me->place.x, -1200,0, -1100,1, -600,1, -600,0, 600,0, 600,1, 1100,1, 1200,0)
        + curve(me->place.z, -350,1, -300,0, 300,0, 350,1));
    const float usual = curve(fresh + near_the_net + out_of_place + a->mark[CLIP_PUTS_AWAY], 0,1, 1,1.2);
    const float volleyer = mix(0.0f, curve(me->place.x, -800,0, -600,0.1, 600,0.1, 800,0), me->rating.volley);
    return usual + volleyer;
}
