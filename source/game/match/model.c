#include "model.h"

#include <stdlib.h>
#include <string.h>

// File: "TS4P", u32 version, then {u32 offset, u32 count} for each table.
enum { VERSION = 1 };

enum { BONES, VERTICES, INDICES, PARTS, PICTURES, BYTES, TABLES };

typedef struct BoneRow {
    int parent;
    Bone rest;
    Matrix34 undo_rest;
    int twin;
    Turn sign;
    int changes_side;
} BoneRow;

static const size_t ROW_SIZE[TABLES] = { sizeof(BoneRow), sizeof(ModelVertex), 4, sizeof(ModelPart), sizeof(ModelPicture), 1 };

bool model_open(Model *model, const void *bytes, size_t size)
{
    *model = (Model){ 0 };
    const char *file = bytes;
    unsigned head[2 + 2 * TABLES];
    if (size < sizeof head || memcmp(bytes, "TS4P", 4) != 0) return false;
    memcpy(head, bytes, sizeof head);
    if (head[1] != VERSION) return false;
    const void *table[TABLES];
    int count[TABLES];
    for (int i = 0; i < TABLES; ++i) {
        const unsigned at = head[2 + 2 * i], rows = head[3 + 2 * i];
        if (at > size || rows > (size - at) / ROW_SIZE[i]) return false;
        table[i] = file + at;
        count[i] = (int)rows;
    }
    if (count[BONES] > MODEL_MOST_BONES || count[BONES] <= BONE_RACKET) return false;
    *model = (Model){ .bone_count = count[BONES],
        .undo_rest = calloc((size_t)count[BONES], sizeof *model->undo_rest),
        .vertices = table[VERTICES],
        .vertex_count = count[VERTICES],
        .indices = table[INDICES],
        .index_count = count[INDICES],
        .parts = table[PARTS],
        .part_count = count[PARTS],
        .pictures = table[PICTURES],
        .picture_count = count[PICTURES],
        .picture_bytes = table[BYTES] };
    if (!model->undo_rest) return false;
    const BoneRow *bones = table[BONES];
    for (int i = 0; i < model->bone_count; ++i) model->undo_rest[i] = bones[i].undo_rest;
    return true;
}

void model_close(Model *model)
{
    free(model->undo_rest);
    *model = (Model){ 0 };
}

Matrix34 matrix_of_bone(const Bone *t)
{
    Spot x = spot_scale(turn_spot(t->turn, (Spot){ 1, 0, 0 }), t->size.x);
    Spot y = spot_scale(turn_spot(t->turn, (Spot){ 0, 1, 0 }), t->size.y);
    Spot z = spot_scale(turn_spot(t->turn, (Spot){ 0, 0, 1 }), t->size.z);
    Matrix34 m = { { x.x, y.x, z.x, t->at.x, x.y, y.y, z.y, t->at.y, x.z, y.z, z.z, t->at.z } };
    return m;
}

Matrix34 matrix_multiply(const Matrix34 *a, const Matrix34 *b)
{
    Matrix34 r;
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 4; ++k)
            r.m[4 * i + k] = a->m[4 * i] * b->m[k] + a->m[4 * i + 1] * b->m[4 + k] + a->m[4 * i + 2] * b->m[8 + k] +
                (k == 3 ? a->m[4 * i + 3] : 0.0f);
    return r;
}
