// What is the same for many shots.
// Each function reads the records in Among and fills in its part of the shot. The numbers are the original's; change them as you like.
#include "shots.h"

void variation_usual(const Among *a, ShotMade *made)
{
    made->variation = made->power;
}

void aim_more_usual(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    const float wide = mix(
        curve(made->grade, 0,40, 0.6,100, 1,200),
        curve(made->grade, 0,50, 0.4,100, 1,250),
        me->meets.skill);
    made->extra_wide = as_share(me->room.left + me->room.right) * wide;
}

static float by_skill(const Among *a, float unskilled, float skilled)
{
    return mix(unskilled, skilled, curve(a->player->meets.skill, 0,0.5, 0.3,0, 0.75,0.25, 1,1));
}

static float to_a_side(const Among *a) { return as_share(a->player->room.left + a->player->room.right); }

void passes_with_finesse(const Among *a, ShotMade *made)
{
    const float grade = made->grade;
    made->extra_side = by_skill(a, curve(grade, 0.4,0, 0.8,100, 1,200), curve(grade, 0.4,0, 0.6,150, 1,350))
        * to_a_side(a);
}

void passes_usual(const Among *a, ShotMade *made)
{
    const float grade = made->grade;
    made->extra_side = by_skill(a, curve(grade, 0.6,0, 1,100), curve(grade, 0.4,0, 0.6,50, 0.8,150, 1,300))
        * to_a_side(a)
        * curve(a->ball->from_x, -1200,0, -1000,1, 1000,1, 1200,0);
}

// A deep or short shot from a low ball.
void net_when_low(const Among *a, ShotMade *made)
{
    const State *me = a->player;
    made->net_chance = error_between(a,
        (me->room.shallow * curve(a->ball->from_y, 90,1, 100,0))
        + (me->room.deep * curve(a->ball->from_y, 90,0.5, 100,0)));
}
