#include "shelf.h"
#include <stdlib.h>
#include <string.h>

// The file, little-endian: "TS4R", 3, count, where the skeleton is, how much of the file a match can begin with; for each
// recording its source file, its number in it, where its description is here and where its data; the skeleton; the descriptions; the data. Lists begin at a multiple of four, so they are used where they are.
typedef struct Row {
    int file, number, at, data;
} Row;

typedef struct Bytes {
    const unsigned char *at;
} Bytes;

static int next_int(Bytes *b)
{
    int v;
    memcpy(&v, b->at, 4);
    b->at += 4;
    return v;
}

static float next_float(Bytes *b)
{
    float v;
    memcpy(&v, b->at, 4);
    b->at += 4;
    return v;
}

static const void *next_list(Bytes *b, int size)
{
    const void *v = b->at;
    b->at += (size + 3) & ~3;
    return v;
}

typedef struct Kept {
    short hangs_on[MOST_BONES];
    Bone rest[MOST_BONES];
    const char *names[MOST_BONES];
    int mirror[MOST_BONES], sideways[4];
    Turn signs[MOST_BONES];
    Packed *packed;
    Recorded *recorded;
    int count;
    const unsigned char *start;
} Kept;

static Spot spot_from(const float *f) { return (Spot){ f[0], f[1], f[2] }; }

static Recorded read_recorded(Bytes b)
{
    Recorded r = { .is_correction = next_int(&b), .seconds = next_float(&b), .tracks = next_int(&b) };
    const bool has_bones = next_int(&b);
    r.path_count = next_int(&b);
    r.path_seconds = next_float(&b);
    if (has_bones) r.bone_of = next_list(&b, 2 * r.tracks);
    r.path = next_list(&b, (int)sizeof(Spot) * r.path_count);
    r.blocks = next_int(&b);
    r.block_frames = next_int(&b);
    r.masks_size = next_int(&b);
    r.block_seconds = next_float(&b);
    r.per_second = next_float(&b);
    r.frame_seconds = next_float(&b);
    r.block_at = next_list(&b, 4 * r.blocks);
    return r;
}

static int bone_called(const Shelf *s, const char *name) { return bone_named(s->names, s->skeleton.count, name_sum(name)); }

// ---- which bone is which ----

static int other_side(const Shelf *s, int bone)
{
    char name[64];
    const char *from = s->names[bone], *left = strstr(from, "Left"), *right = strstr(from, "Right"), *side = left ? left : right;
    if (!side) return bone;
    const int before = (int)(side - from);
    memcpy(name, from, (size_t)before);
    strcpy(name + before, left ? "Right" : "Left");
    strcat(name, side + (left ? 4 : 5));
    return bone_called(s, name);
}

static void tell_bones(Shelf *s, Kept *k)
{
    static const char *const MIDDLE[] = { "B_LeftHips_Connect", "B_RightHips_Connect", "B_LeftShoulder_Connect",
        "B_RightShoulder_Connect", "B_Spine1", "B_Spine2", "B_Neck", "B_Head" };
    static const char *const SIDEWAYS[] = { "B_Hips", "B_Racket_Handle", "B_Prop1", "B_Prop2" };
    const Turn limb = { -1, -1, 1, 1 }, spine = { 1, -1, -1, 1 }, middle = { -1, 1, -1, 1 };
    for (int i = 0; i < s->skeleton.count; ++i) {
        k->mirror[i] = other_side(s, i);
        k->signs[i] = limb;
    }
    k->signs[0] = k->signs[bone_called(s, "B_Spine")] = spine;
    for (int i = 0; i < 8; ++i) k->signs[bone_called(s, MIDDLE[i])] = middle;
    for (int i = 0; i < 4; ++i) k->sideways[i] = bone_called(s, SIDEWAYS[i]);
    s->build = (Build){ k->mirror, k->signs, k->sideways, 4,
        { bone_called(s, "B_Spine"), bone_called(s, "B_Spine1"), bone_called(s, "B_Spine2") }, bone_called(s, "B_LeftHand"),
        bone_called(s, "B_RightHand"), bone_called(s, "B_Racket_Handle") };
}

// ---- from the packed file ----

static const Recorded *piece(const Kept *k, const Row *rows, int count, PieceOf p)
{
    int low = 0, high = count;
    while (low < high) {
        const int mid = (low + high) / 2;
        if (rows[mid].file < p.file || (rows[mid].file == p.file && rows[mid].number < p.number))
            low = mid + 1;
        else
            high = mid;
    }
    return low < count && rows[low].file == p.file && rows[low].number == p.number ? k->recorded + low : NULL;
}

static void read_skeleton(Shelf *s, Kept *k, Bytes b)
{
    const int count = s->skeleton.count = next_int(&b);
    memcpy(k->hangs_on, next_list(&b, 2 * count), 2 * (size_t)count);
    s->skeleton.hangs_on = k->hangs_on; // the racket goes from hand to hand while bones are laid (correct.c)
    const float *rest = next_list(&b, 48 * count);
    for (int i = 0; i < count; ++i, rest += 12)
        k->rest[i] = (Bone){ .at = spot_from(rest), .turn = { rest[4], rest[5], rest[6], rest[7] }, .size = spot_from(rest + 8) };
    s->skeleton.rest = k->rest;
    next_int(&b);
    const char *name = (const char *)b.at;
    for (int i = 0; i < count; ++i, name += strlen(name) + 1) k->names[i] = name;
    s->names = k->names;
    tell_bones(s, k);
}

static void lay_out_recordings(Shelf *s, const Tables *t, const Row *rows)
{
    Kept *k = s->kept;
    k->recorded = malloc(sizeof *k->recorded * (size_t)k->count);
    for (int i = 0; i < k->count; ++i) {
        k->recorded[i] = read_recorded((Bytes){ k->start + rows[i].at });
        k->recorded[i].data = k->start + rows[i].data;
    }
    s->count = t->recording_count;
    k->packed = malloc(sizeof *k->packed * (size_t)s->count);
    for (int i = 0; i < s->count; ++i) {
        const RecordingPieces *p = t->pieces + i;
        k->packed[i] = (Packed){ piece(k, rows, k->count, p->first), p->split > 0.0f ? piece(k, rows, k->count, p->rest) : NULL,
            p->split };
    }
    s->recordings = k->packed;
}

bool shelf_open(Shelf *s, const Tables *t, const void *pack)
{
    *s = (Shelf){ 0 };
    const unsigned char *start = pack;
    if (memcmp(start, "TS4R", 4)) return false;
    Bytes b = { start + 4 };
    if (next_int(&b) != 3) return false;
    Kept *k = s->kept = calloc(1, sizeof *k);
    k->start = start;
    k->count = next_int(&b);
    const Bytes bones = { start + next_int(&b) };
    next_int(&b); // how much of the file a match can begin with: for whoever loads it
    read_skeleton(s, k, bones);
    lay_out_recordings(s, t, (const Row *)b.at);
    return true;
}

// Every movement ends where the next one in the file begins; that the last one that is half there counts as missing is enough.
void shelf_filled(Shelf *s, size_t size)
{
    Kept *k = s->kept;
    const unsigned char *end = k->start + size, *last = k->start;
    for (int i = 0; i < k->count; ++i)
        if (k->recorded[i].data < end && k->recorded[i].data > last) last = k->recorded[i].data;
    for (int i = 0; i < k->count; ++i) k->recorded[i].is_missing = size && k->recorded[i].data >= last;
}

void shelf_close(Shelf *s)
{
    Kept *k = s->kept;
    if (k) {
        free(k->packed);
        free(k->recorded);
    }
    free(k);
    *s = (Shelf){ 0 };
}
