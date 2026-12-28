#include "facts.h"
#include "../move/steer.h"

static float grade_worth(Grade g)
{
    static const float WORTH[] = { 0, 1, 0.75f, 0.5f, 0.25f, 0 };
    return WORTH[g];
}

void grade_facts(GradeFacts *f, const ShotGrades *g, Grade power, Grade control, bool is_receiving)
{
    const Span none = { 0, 0 };
    f->power = power ? g->power[power - 1] : none;
    f->aim = control ? g->aim[control - 1] : none;
    f->error = control ? g->error[control - 1] : none;
    f->power_worth = grade_worth(power);
    f->formulas = g->formulas[is_receiving];
}

static bool points(Spot stick, StickSector s)
{
    return arc_cosine(spot_dot(stick, circle(s.way * DEGREE))) * 2 < s.cone * DEGREE;
}

StickSays stick_says(Stick s, const StickRules *k)
{
    StickSays f = { 0 };
    if (s.along * s.along + s.across * s.across < k->rest * k->rest) {
        f.still = true;
        return f;
    }
    const Spot way = spot_unit((Spot){ s.across, s.along, 0 });
    f.up = points(way, k->up);
    f.low = points(way, k->low);
    f.high = points(way, k->high);
    f.down = points(way, k->down);
    f.sideways = f.low || f.high;
    return f;
}

bool retreats_from_net(bool did, bool forced, float place_x, float contact_x, bool is_ground_stroke, bool is_ready)
{
    const float NEAR_NET = -600, FAR = 300; // cm
    return did || (!forced && place_x > NEAR_NET && place_x - contact_x > FAR && is_ground_stroke && is_ready);
}
