#include "recording.h"
#include <string.h>

enum { MOST_DEGREE = 3 };

static const Turn NO_TURN = { 0.0f, 0.0f, 0.0f, 1.0f };

// ---- numbers in the data, low byte first ----

typedef struct Reader {
    const unsigned char *at, *start;
} Reader;

static unsigned read_short(Reader *r)
{
    r->at += 2;
    return (unsigned)(r->at[-1] << 8 | r->at[-2]);
}

static float read_float(Reader *r)
{
    float f;
    memcpy(&f, r->at, 4);
    r->at += 4;
    return f;
}

static void align(Reader *r, int to)
{
    while ((r->at - r->start) % to) ++r->at;
}

// ---- curves ----

// Where on a curve: the bends that count at this moment, and how much each does.
typedef struct Curve {
    int points, degree, first;
    float share[MOST_DEGREE + 1];
} Curve;

static int stretch_at(const unsigned char *knots, int points, int degree, int frame)
{
    if (frame >= knots[points + 1]) return points;
    if (frame <= knots[0]) return degree;
    int low = degree, high = points + 1, mid = (low + high) / 2;
    while (frame < knots[mid] || frame >= knots[mid + 1]) {
        if (frame < knots[mid])
            high = mid;
        else
            low = mid;
        mid = (low + high) / 2;
    }
    return mid;
}

static void shares_at(Curve *c, const float *knot, float t)
{
    float *share = c->share;
    if (c->degree == 1) {
        const float since = t - knot[0], left = knot[1] - t;
        const float done = since / (left + since);
        share[0] = 1.0f - done;
        share[1] = done;
        return;
    }
    share[0] = 1.0f;
    for (int i = 1; i <= c->degree; ++i) {
        float from_before = 0.0f;
        for (int k = 0; k < i; ++k) {
            const float right = knot[c->degree + k] - t, left = t - knot[c->degree - i + k];
            const float part = share[k] / (right + left);
            share[k] = right * part + from_before;
            from_before = left * part;
        }
        share[i] = from_before;
    }
}

static Curve read_curve(Reader *r, int frame, float t, float frame_seconds)
{
    Curve c;
    c.points = (int)read_short(r);
    c.degree = *r->at++;
    const unsigned char *knots = r->at;
    const int in = stretch_at(knots, c.points, c.degree, frame);
    float knot[2 * MOST_DEGREE];
    for (int i = 0; i < 2 * c.degree; ++i) knot[i] = (float)knots[in - c.degree + 1 + i] * frame_seconds;
    r->at = knots + c.points + c.degree + 2;
    c.first = in - c.degree;
    shares_at(&c, knot, t);
    return c;
}

static float along_curve(const Curve *c, const float *point, int apart)
{
    float sum = 0.0f;
    for (int i = c->degree; i >= 0; --i) sum += point[i * apart] * c->share[i];
    return sum;
}

// The moment that is read, in a block of a recording.
typedef struct Moment {
    int frame;
    float seconds, frame_seconds;
} Moment;

// Each of x, y and z is fixed (bits 0 to 2), a curve between two limits (bits 4 to 6), or as usual.
static Spot read_spot(Reader *r, const Moment *m, unsigned mask, bool is_fine, float usual)
{
    float out[3], from[3], to[3];
    Curve c = { 0 };
    const bool has_curve = mask & 0xF0;
    if (has_curve) c = read_curve(r, m->frame, m->seconds, m->frame_seconds);
    align(r, 4);
    int curves = 0;
    for (int k = 0; k < 3; ++k) {
        const bool is_fixed = mask >> k & 1, is_curve = !is_fixed && mask >> (k + 4) & 1;
        out[k] = from[k] = is_fixed || is_curve ? read_float(r) : usual;
        to[k] = is_curve ? read_float(r) : from[k];
        curves += is_curve;
    }
    if (has_curve) {
        align(r, 2);
        const unsigned char *start = r->at;
        const int size = curves * (is_fine ? 2 : 1);
        float point[MOST_DEGREE + 1][3];
        r->at += c.first * size;
        for (int i = 0; i <= c.degree; ++i)
            for (int k = 0; k < 3; ++k) {
                point[i][k] = out[k];
                if (mask >> k & 1 || !(mask >> (k + 4) & 1)) continue;
                const float share = is_fine ? (float)read_short(r) / 65535.0f : (float)*r->at++ / 255.0f;
                point[i][k] = between(from[k], to[k], share);
            }
        for (int k = 0; k < 3; ++k) out[k] = along_curve(&c, &point[0][k], 3);
        r->at = start + (c.points + 1) * size;
    }
    align(r, 4);
    return (Spot){ out[0], out[1], out[2] };
}

// Three of the four numbers in 12 bits each; the fourth, the largest, follows from them.
static Turn unpack_turn(const unsigned char *p)
{
    const int packed[3] = { (p[1] << 8 | p[0]) & 0xFFF, (p[2] << 8 | p[1]) >> 4, (p[4] << 8 | p[3]) & 0xFFF };
    const float ROOT_HALF = 0.70710677f; // the most any of the three smaller ones can be
    float part[3];
    for (int i = 0; i < 3; ++i) part[i] = ((float)packed[i] / 2047.0f - 1.0f) * ROOT_HALF;
    const float left = 1.0f - spot_dot((Spot){ part[0], part[1], part[2] }, (Spot){ part[0], part[1], part[2] });
    const float root = sqrtf(at_least(left, 0.0f));
    const int missing = p[4] >> 4 & 3;
    float t[4];
    for (int i = 0, k = 0; i < 4; ++i) t[i] = i == missing ? (p[4] >> 6 & 1 ? -root : root) : part[k++];
    return (Turn){ t[0], t[1], t[2], t[3] };
}

enum { TURN_SIZE = 5 };

static Turn read_turn(Reader *r, const Moment *m, unsigned mask)
{
    Turn out = NO_TURN;
    if (mask & 0xF0) {
        const Curve c = read_curve(r, m->frame, m->seconds, m->frame_seconds);
        Turn point[MOST_DEGREE + 1];
        for (int i = 0; i <= c.degree; ++i) point[i] = unpack_turn(r->at + (c.first + i) * TURN_SIZE);
        out = (Turn){ along_curve(&c, &point[0].x, 4), along_curve(&c, &point[0].y, 4), along_curve(&c, &point[0].z, 4),
            along_curve(&c, &point[0].w, 4) };
        r->at += (c.points + 1) * TURN_SIZE;
    } else if (mask & 0x0F) {
        out = unpack_turn(r->at);
        r->at += TURN_SIZE;
    }
    align(r, 4);
    return out;
}

// Where the recording has every bone at a moment.
static void recorded_bones(const Recorded *rec, float seconds, Bone *track)
{
    int block = (int)(seconds * rec->per_second);
    if (block < 0) block = 0;
    if (block > rec->blocks - 1) block = rec->blocks - 1;
    const float t = seconds - rec->block_seconds * (float)block;
    const Moment m = { (unsigned char)(int)(t * rec->per_second * (float)(rec->block_frames - 1)), t, rec->frame_seconds };

    const unsigned char *mask = rec->data + rec->block_at[block];
    Reader r = { mask + rec->masks_size, rec->data };
    for (int i = 0; i < rec->tracks; ++i, mask += 4) {
        track[i].at = read_spot(&r, &m, mask[1], mask[0] & 3, 0.0f);
        track[i].turn = read_turn(&r, &m, mask[2]);
        track[i].size = read_spot(&r, &m, mask[3], mask[0] >> 6, 1.0f);
    }
}

// ---- mixing ----

static Turn turn_onto(Turn sum, Turn t, float share)
{
    if (turn_dot(sum, t) < 0.0f) share = -share; // the short way round
    return (Turn){ sum.x + t.x * share, sum.y + t.y * share, sum.z + t.z * share, sum.w + t.w * share };
}

static void add_bone(Bone *sum, const Bone *b, float weight)
{
    sum->at = spot_add(sum->at, spot_scale(b->at, weight));
    sum->turn = turn_onto(sum->turn, b->turn, weight);
    sum->size = spot_add(sum->size, spot_scale(b->size, weight));
}

static void end_mix(Bones *b, Bone *own, float *weight)
{
    const float least = 0.05f;
    const int count = b->skeleton->count;
    for (int i = 0; i < count; ++i) {
        if (weight[i] <= least) {
            const float k = least - weight[i];
            add_bone(&own[i], &b->skeleton->rest[i], k);
            weight[i] = weight[i] + k;
        }
        const float k = 1.0f / weight[i];
        own[i] = (Bone){ spot_scale(own[i].at, k), turn_normal(own[i].turn), spot_scale(own[i].size, k) };
    }
}

static void add_correction(Bone *b, const Bone *by, float weight)
{
    const float rest = 1.0f - weight;
    const Bone full = bone_on(by, b);
    const Turn old = { b->turn.x * rest, b->turn.y * rest, b->turn.z * rest, b->turn.w * rest };
    b->at = spot_between(b->at, spot_add(by->at, turn_spot(by->turn, b->at)), weight);
    b->size = spot_between(b->size, full.size, weight);
    b->turn = turn_normal(turn_onto(old, full.turn, weight));
}

bool recording_was_missing;

static void lay_recording(const Mixed *m, Bones *b, Bone *own, float *weight)
{
    const Recorded *r = m->r;
    Bone track[MOST_BONES];
    recorded_bones(r, r->seconds * m->share_of_time, track);
    track[0].turn = turn_mul(turn_of((Spot){ 0.0f, 1.0f, 0.0f }, m->lean), track[0].turn);
    for (int k = 0; k < r->tracks; ++k) {
        const int bone = r->bone_of ? r->bone_of[k] : k;
        if (bone < 0 || bone >= b->skeleton->count) continue;
        if (r->is_correction) {
            add_correction(&own[bone], &track[k], m->weight);
        } else {
            add_bone(&own[bone], &track[k], m->weight);
            weight[bone] += m->weight;
        }
    }
}

static void lay_recordings(const Mixed *m, int count, bool corrections, Bones *b, Bone *own, float *weight)
{
    const float NOTHING = 0x1p-23f;
    for (int i = 0; i < count; ++i) {
        if (m[i].weight < NOTHING || m[i].r->is_correction != corrections) continue;
        if (m[i].r->is_missing)
            recording_was_missing = true;
        else
            lay_recording(&m[i], b, own, weight);
    }
}

void mix_recordings(const Mixed *m, int count, Bones *b)
{
    Bone *own = own_bones(b);
    float weight[MOST_BONES] = { 0.0f };
    memset(own, 0, (size_t)b->skeleton->count * sizeof *own);
    lay_recordings(m, count, false, b, own, weight);
    end_mix(b, own, weight);
    lay_recordings(m, count, true, b, own, weight);
}
