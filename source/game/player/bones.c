#include "bones.h"

static Spot spot_mul(Spot a, Spot b) { return (Spot){ a.x * b.x, a.y * b.y, a.z * b.z }; }

Turn turn_of(Spot axis, float angle)
{
    const float half = angle * 0.5f, s = sinf(half);
    return (Turn){ axis.x * s, axis.y * s, axis.z * s, cosf(half) };
}

Turn turn_mul(Turn a, Turn b)
{
    const Spot p = { a.x, a.y, a.z }, q = { b.x, b.y, b.z }, c = spot_cross(p, q);
    return (Turn){ (b.x * a.w + c.x) + a.x * b.w, (b.y * a.w + c.y) + a.y * b.w, (b.z * a.w + c.z) + a.z * b.w,
        a.w * b.w - spot_dot(p, q) };
}

static Turn turn_back(Turn t) { return (Turn){ -t.x, -t.y, -t.z, t.w }; }

Turn turn_since(Turn now, Turn before)
{
    Turn t = turn_mul(now, turn_back(before));
    t.w = turn_dot(now, before);
    return t;
}

static Turn turn_scale(Turn t, float k) { return (Turn){ t.x * k, t.y * k, t.z * k, t.w * k }; }

static Turn turn_add(Turn a, Turn b) { return (Turn){ a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w }; }

Turn turn_normal(Turn t) { return turn_scale(t, 1.0f / sqrtf(turn_dot(t, t))); }

Turn turn_between(Turn a, Turn b, float share)
{
    float along = turn_dot(a, b), way = 1.0f, of_a, of_b;
    if (along < 0.0f) {
        along = -along;
        way = -1.0f;
    }
    if (along < 0.999f) {
        const float angle = arc_cosine(along), done = angle * share;
        const float over = 1.0f / sqrtf(1.0f - along * along);
        of_a = sinf(angle - done) * over;
        of_b = sinf(done) * over * way;
    } else {
        of_a = 1.0f - share;
        of_b = way * share;
    }
    return turn_normal(turn_add(turn_scale(b, of_b), turn_scale(a, of_a)));
}

Spot turn_spot(Turn q, Spot v)
{
    const float along = spot_dot((Spot){ q.x, q.y, q.z }, v), rest = q.w * q.w + -0.5f;
    const Spot across = spot_cross((Spot){ q.x, q.y, q.z }, v);
    const Spot half = { q.w * across.x + (along * q.x + v.x * rest), q.w * across.y + (along * q.y + v.y * rest),
        q.w * across.z + (along * q.z + v.z * rest) };
    return spot_add(half, half);
}

Spot bone_point(const Bone *b, Spot p) { return spot_add(turn_spot(b->turn, spot_mul(p, b->size)), b->at); }

// A bone's size does not move what hangs on it.
Bone bone_on(const Bone *b, const Bone *own)
{
    return (Bone){ spot_add(b->at, turn_spot(b->turn, own->at)), turn_mul(b->turn, own->turn), spot_mul(own->size, b->size) };
}

static Bone bone_seen_from(const Bone *b, const Bone *placed)
{
    const Turn back = turn_back(b->turn);
    const Spot base = turn_spot(back, b->at), at = turn_spot(back, placed->at);
    const Spot over = { 1.0f / b->size.x, 1.0f / b->size.y, 1.0f / b->size.z };
    return (Bone){ spot_sub(at, base), turn_mul(back, placed->turn), spot_mul(placed->size, over) };
}

void bones_to_rest(Bones *b)
{
    for (int i = 0; i < b->skeleton->count; ++i) {
        b->own[i] = b->skeleton->rest[i];
        b->state[i] = PLACED_IS_OLD;
    }
    b->all_placed = false;
    b->all_own = true;
}

Bone *own_bones(Bones *b)
{
    for (int i = 0; i < b->skeleton->count; ++i) b->state[i] = PLACED_IS_OLD;
    b->all_placed = false;
    b->all_own = true;
    return b->own;
}

static const Bone *own_bones_seen(Bones *b)
{
    if (!b->all_own)
        for (int i = 0; i < b->skeleton->count; ++i) {
            if (!(b->state[i] & OWN_IS_OLD)) continue;
            const int on = b->skeleton->hangs_on[i];
            b->own[i] = on == -1 ? b->placed[i] : bone_seen_from(&b->placed[on], &b->placed[i]);
            b->state[i] &= ~OWN_IS_OLD;
        }
    b->all_own = true;
    return b->own;
}

Bone *own_bones_changed(Bones *b)
{
    own_bones_seen(b);
    return own_bones(b);
}

const Bone *placed_bones(Bones *b)
{
    if (!b->all_placed)
        for (int i = 0; i < b->skeleton->count; ++i) {
            if (!(b->state[i] & PLACED_IS_OLD)) continue;
            const int on = b->skeleton->hangs_on[i];
            b->placed[i] = on == -1 ? b->own[i] : bone_on(&b->placed[on], &b->own[i]);
            b->state[i] &= ~PLACED_IS_OLD;
        }
    b->all_placed = true;
    return b->placed;
}

Bone *placed_bones_changed(Bones *b)
{
    placed_bones(b);
    for (int i = 0; i < b->skeleton->count; ++i) b->state[i] = OWN_IS_OLD;
    b->all_own = false;
    b->all_placed = true;
    return b->placed;
}

const Bone *placed_bone(Bones *b, int bone)
{
    if (b->state[bone] & PLACED_IS_OLD) {
        const int on = b->skeleton->hangs_on[bone];
        b->placed[bone] = on == -1 ? b->own[bone] : bone_on(placed_bone(b, on), &b->own[bone]);
        b->state[bone] &= ~PLACED_IS_OLD;
    }
    return &b->placed[bone];
}

Bone *placed_bone_changed(Bones *b, int bone)
{
    const int count = b->skeleton->count;
    const short *hangs_on = b->skeleton->hangs_on;
    b->state[bone] |= IS_BELOW;
    for (int i = bone + 1; i < count; ++i) {
        const int on = hangs_on[i];
        if (on < 0 || !(b->state[on] & IS_BELOW)) continue;
        if (b->state[i] & OWN_IS_OLD) {
            b->own[i] = bone_seen_from(placed_bone(b, on), &b->placed[i]);
            b->state[i] &= ~OWN_IS_OLD;
        }
        b->state[i] |= IS_BELOW;
        b->all_placed = false;
    }
    for (int i = bone + 1; i < count; ++i)
        if (b->state[i] & IS_BELOW) b->state[i] = (b->state[i] & ~IS_BELOW) | PLACED_IS_OLD;
    placed_bone(b, bone);
    b->state[bone] = OWN_IS_OLD;
    b->all_own = false;
    return &b->placed[bone];
}

uint32_t name_sum(const char *name)
{
    uint32_t sum = 0xFFFFFFFFu;
    for (; *name; ++name) {
        sum ^= (unsigned char)*name;
        for (int i = 0; i < 8; ++i) sum = sum >> 1 ^ (sum & 1 ? 0xEDB88320u : 0);
    }
    return ~sum;
}

int bone_named(const char *const *names, int count, uint32_t sum)
{
    for (int i = 0; i < count; ++i)
        if (name_sum(names[i]) == sum) return i;
    return -1;
}
