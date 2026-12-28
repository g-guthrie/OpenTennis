#include "correct.h"

#include <float.h>

static void mirror_bones(const Build *m, Bone *b, int count)
{
    Bone was[MOST_BONES];
    for (int i = 0; i < count; ++i) was[i] = b[m->mirror[i]];
    was[m->back[0]].turn = turn_mul(was[m->back[0]].turn, turn_of((Spot){ 0.0f, 0.0f, 1.0f }, HALF_TURN));
    for (int i = 0; i < count; ++i) {
        const Turn t = was[i].turn, s = m->mirror_signs[i];
        b[i] = (Bone){ was[i].at, { t.x * s.x, t.y * s.y, t.z * s.z, t.w * s.w }, was[i].size };
    }
    // The bones that begin the four limbs are set in differently on either side.
    for (int i = 16; i <= 23; i += 7) {
        const Turn t = was[i].turn;
        b[i].turn = (Turn){ -t.w, t.z, t.y, -t.x };
    }
    for (int i = 1; i <= 6; i += 5) {
        const Turn t = was[i].turn;
        b[i].turn = (Turn){ -t.z, -t.w, -t.x, -t.y };
    }
    for (int i = 0; i < m->sideways_count; ++i) b[m->sideways[i]].at.z *= -1.0f;
    b[0].turn = turn_mul(turn_of((Spot){ 0.0f, 1.0f, 0.0f }, -HALF_TURN), b[0].turn);
}

static void choose_hand(const Correct *c, Skeleton *s, Bones *b)
{
    Bone *own = own_bones(b);
    if (c->is_left) mirror_bones(c->build, own, s->count);
    s->hangs_on[c->build->racket] = (short)(c->is_left ? c->build->hand_left : c->build->hand_right);
}

static void take_shape(const Shape *s, Bones *b)
{
    Bone *own = own_bones_changed(b);
    for (int i = 0; i < b->skeleton->count; ++i) {
        const Spot k = s->stretch[i], p = own[i].at;
        own[i].at = (Spot){ p.x * k.x, p.y * k.y, p.z * k.z };
        own[i].size = s->size[i];
    }
}

static void twist_back(const Correct *c, Bones *b)
{
    if (c->twist <= 0.0f) return;
    Bone *own = own_bones(b);
    const float most = HALF_TURN / 4.0f, off = within(-c->facing_off, -most, most);
    const Turn t = turn_of((Spot){ 1.0f, 0.0f, 0.0f }, off * c->twist / 3.0f);
    for (int i = 0; i < 3; ++i) {
        Turn *bone = &own[c->build->back[i]].turn;
        *bone = turn_mul(*bone, t);
    }
}

// Returns false when it only turned as far as it may.
static bool aim_bone(const Aim *a, Spot target, Bone *b)
{
    const Spot way = spot_sub(target, b->at);
    const float far = spot_length(way);
    Spot to = spot_scale(way, 1.0f / far);
    bool reaches = true;
    if (spot_dot(to, a->rest) < cosf(a->widest)) {
        to = turn_spot(turn_of(spot_unit(spot_cross(a->rest, to)), a->widest), a->rest);
        reaches = false;
    }
    const Spot points = turn_spot(b->turn, a->axis);
    Turn t = turn_of(spot_unit(spot_cross(points, to)), arc_cosine(spot_dot(to, points)));

    // The grip lies beside the axis: turn by that much less.
    const float beside = spot_length(spot_cross(a->axis, a->grip));
    if (beside > 0.0f) t = turn_mul(t, turn_of(spot_unit(spot_cross(points, turn_spot(b->turn, a->grip))), -asinf(beside / far)));
    b->turn = turn_mul(t, b->turn);
    return reaches;
}

static void follow_spot(const Correct *c, Bones *b)
{
    const Follow *f = c->follow;
    Following *now = c->following;
    if (!f->is_on) return;
    now->share = within((now->is_active ? f->in : f->out) + now->share, 0.0f, 1.0f);
    if (now->share <= 0.0f) return;

    const Spot ahead = { 0.0f, 0.0f, 1.0f };
    const Aim aim = { ahead, f->grip, turn_spot(placed_bone(b, f->rest_on)->turn, ahead), f->widest };
    const Spot target = spot_sub(now->target, c->place);
    Bone *bone = placed_bone_changed(b, f->bone);
    Turn t = now->turn;
    const Spot way = spot_sub(bone->at, target);
    if (now->is_active && spot_dot(way, way) > 900.0f) { // not when it is nearer than 30
        Bone aimed = *bone;
        aim_bone(&aim, target, &aimed);
        now->turn = t = turn_between(turn_since(aimed.turn, bone->turn), now->turn, f->steady);
    }
    bone->turn = turn_mul(turn_between((Turn){ 0.0f, 0.0f, 0.0f, 1.0f }, t, now->share), bone->turn);
}

// The racket keeps its size whatever the arm's is; fingers have the hand's.
static void size_hands(const Correct *c, Bones *b)
{
    enum { HAND = 29, FIRST_FINGER = 31, FINGERS = 38 };

    Bone *placed = placed_bones_changed(b);
    placed[c->build->racket].size = (Spot){ 1.0f, 1.0f, 1.0f };
    const float k = c->shape->stretch[HAND].x;
    for (int i = 0; i < FINGERS; ++i) placed[FIRST_FINGER + i].size = (Spot){ k, k, k };
}

static void stay_above_ground(const Correct *c, Bones *b)
{
    float lowest = FLT_MAX;
    for (int i = 0; i < 2; ++i) lowest = at_most(placed_bone(b, c->feet[i])->at.y, lowest);
    const float lift = c->ground - lowest;
    if (lift < 0.0f) return;
    Bone *hips = placed_bone_changed(b, c->hips);
    hips->at = spot_add(hips->at, (Spot){ 0.0f, at_most(lift, c->most_lift), 0.0f });
}

void correct_bones(const Correct *c, Skeleton *s, Bones *b)
{
    choose_hand(c, s, b);
    take_shape(c->shape, b);
    twist_back(c, b);
    follow_spot(c, b);
    size_hands(c, b);
    stay_above_ground(c, b);
}
