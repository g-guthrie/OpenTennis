#include "reach.h"

#include <float.h>

// ---- inside a block ----

static float volume(Spot a, Spot b, Spot c, Spot d)
{
    return spot_dot(spot_sub(b, a), spot_cross(spot_sub(c, a), spot_sub(d, a)));
}

// How much each corner counts for a spot in the block: the volume that the spot and the three other corners enclose, as a
// share of the whole. False: it is outside.
static bool shares_in_block(const ReachRoom *r, const ReachBlock *b, Spot at, float share[REACHES])
{
    Spot corner[REACHES];
    for (int i = 0; i < REACHES; ++i) corner[i] = r->spots[b->corner[i].spot];
    const float whole = volume(corner[0], corner[1], corner[2], corner[3]);
    for (int i = 0; i < REACHES; ++i) {
        const Spot was = corner[i];
        corner[i] = at;
        share[i] = volume(corner[0], corner[1], corner[2], corner[3]) / whole;
        corner[i] = was;
        if (share[i] < 0.0f) return false;
    }
    return true;
}

// ---- outside of all: the nearest spot of the outer faces ----

// The same for a spot over a face: where the perpendicular from it meets the plane. False: that is beside the face.
static bool shares_in_face(const Spot corner[3], Spot at, float share[3])
{
    const Spot ab = spot_sub(corner[1], corner[0]), ac = spot_sub(corner[2], corner[0]), off = spot_sub(at, corner[0]);
    const Spot up = spot_cross(ab, ac);
    const float whole = spot_dot(up, up);
    share[1] = spot_dot(spot_cross(off, ac), up) / whole;
    share[2] = spot_dot(spot_cross(ab, off), up) / whole;
    share[0] = 1.0f - share[1] - share[2];
    return share[0] >= 0.0f && share[1] >= 0.0f && share[2] >= 0.0f;
}

static Spot spot_of(const Spot corner[3], const float share[3])
{
    Spot s = { 0.0f, 0.0f, 0.0f };
    for (int i = 0; i < 3; ++i) s = spot_add(s, spot_scale(corner[i], share[i]));
    return s;
}

static float square_between(Spot a, Spot b) { return spot_dot(spot_sub(a, b), spot_sub(a, b)); }

// The nearest spot of a face, on one of its edges when the perpendicular misses it. Returns how far that is, squared.
static float nearest_on_face(const Spot corner[3], Spot at, float share[3])
{
    if (shares_in_face(corner, at, share)) return square_between(at, spot_of(corner, share));
    float nearest = FLT_MAX;
    for (int i = 0; i < 3; ++i) {
        const int next = (i + 1) % 3;
        const Spot edge = spot_sub(corner[next], corner[i]);
        const float along = within(spot_dot(spot_sub(at, corner[i]), edge) / spot_dot(edge, edge), 0.0f, 1.0f);
        float on_edge[3] = { 0.0f, 0.0f, 0.0f };
        on_edge[i] = 1.0f - along;
        on_edge[next] = along;
        const float far = square_between(at, spot_of(corner, on_edge));
        if (far >= nearest) continue;
        nearest = far;
        for (int k = 0; k < 3; ++k) share[k] = on_edge[k];
    }
    return nearest;
}

typedef struct Nearest {
    const ReachFace *face; // NULL: there is none
    float share[3];
    Spot at;
} Nearest;

static Nearest nearest_of_all(const ReachRoom *r, Spot at)
{
    Nearest best = { 0 };
    float least = FLT_MAX;
    for (int i = 0; i < r->face_count; ++i) {
        Nearest n = { .face = &r->faces[i] };
        Spot corner[3];
        for (int k = 0; k < 3; ++k) corner[k] = r->spots[n.face->spot[k]];
        const float far = nearest_on_face(corner, at, n.share);
        if (far >= least) continue;
        least = far;
        n.at = spot_of(corner, n.share);
        best = n;
    }
    return best;
}

// ---- both ----

static int recording_for(const ReachBlock *b, int spot)
{
    for (int i = 0; i < REACHES; ++i)
        if (b->corner[i].spot == spot) return b->corner[i].recording;
    return NO_RECORDING;
}

void mix_for(const ReachRoom *r, Spot at, ReachMix *mix)
{
    for (int i = 0; i < r->block_count; ++i) {
        const ReachBlock *b = &r->blocks[i];
        if (!shares_in_block(r, b, at, mix->share)) continue;
        for (int k = 0; k < REACHES; ++k) mix->recording[k] = b->corner[k].recording;
        return;
    }
    const Nearest n = nearest_of_all(r, at);
    if (!n.face) return;
    for (int k = 0; k < 3; ++k) {
        mix->recording[k] = recording_for(&r->blocks[n.face->block], n.face->spot[k]);
        mix->share[k] = n.share[k];
    }
    mix->recording[3] = NO_RECORDING;
    mix->share[3] = 0.0f;
}

Spot nearest_reach(const ReachRoom *r, Spot at)
{
    float share[REACHES];
    for (int i = 0; i < r->block_count; ++i)
        if (shares_in_block(r, &r->blocks[i], at, share)) return at;
    const Nearest n = nearest_of_all(r, at);
    return n.face ? n.at : at;
}
