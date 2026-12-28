#include "computer.h"
#include "../names.h"

// ---- the shot ----

static Kind pick_kind(const ShotHabit *h, bool puts_away, Random *dice)
{
    float w[5] = { h->slice, h->topspin, h->flat, h->drop, h->lob };
    static const Kind kinds[5] = { SLICE, TOPSPIN, FLAT, DROP_SHOT, LOB };
    if (puts_away) { // only what is hit hard
        w[0] = w[3] = w[4] = 0.0f;
        if (w[2] + w[1] < 0.01f) w[2] = 1.0f;
    }
    const float drawn = random_between(dice, 0.0f, w[0] + w[1] + w[2] + w[3] + w[4]);
    float from = 0.0f;
    for (int i = 0; i < 5; ++i) {
        if (from < drawn && drawn < from + w[i]) return kinds[i];
        from = from + w[i];
    }
    return FLAT;
}

static float pick_third(float back, float none, float forth, Random *dice)
{
    const float drawn = random_between(dice, 0.0f, back + none + forth);
    if (0.0f < drawn && drawn < back) return -1.0f;
    if (back + none < drawn && drawn < back + none + forth) return 1.0f;
    return 0.0f;
}

ShotWish wish_shot(const ShotHabit *h, bool puts_away, bool is_far, ShotTime t, Random *dice)
{
    const float turn = is_far ? -1.0f : 1.0f;
    const Kind kind = pick_kind(h, puts_away, dice);
    ShotWish w = { .is_drop_shot = kind == DROP_SHOT, .button = kind == DROP_SHOT ? SLICE : kind, .comes_in = h->comes_in };
    w.aim_x = turn * pick_third(h->left, h->centre, h->right, dice);
    w.aim_z = turn * pick_third(h->close, h->halfway, h->deep, dice);
    w.held = at_most(h->holds, (float)(t.since < t.longest ? t.since : t.longest) / (float)t.longest);
    return w;
}

bool is_running_in(Spot place, Spot facing, float speed)
{
    const float degrees = atan2f(facing.z, facing.x) / DEGREE;
    if (speed <= 2.0f) return false;
    if (degrees < 0.0f) return place.z > 0.0f && degrees < -75.0f && degrees > -105.0f;
    return place.z < 0.0f && degrees > 75.0f && degrees < 105.0f;
}

// ---- its hands ----

bool presses_now(int contact, int now, int most) { return contact != INT32_MAX && contact >= 0 && contact - now <= most; }
