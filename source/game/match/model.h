// A player's body: skeleton, skin and pictures, read from a player pack.
#ifndef GAME_DRAWN_MODEL_H
#define GAME_DRAWN_MODEL_H

#include <stddef.h>

#include "../player/bones.h"

enum { MODEL_MOST_BONES = 128, BONE_RACKET = 30 };

typedef enum PartMode { PART_SOLID, PART_CUT_OUT, PART_SEE_THROUGH } PartMode;

typedef struct ModelPart {
    unsigned first_index, index_count;
    int colour_picture, normal_picture; // -1: none
    PartMode mode;
    int two_sided;
    int in_bone_space; // the racket: its points are relative to its one bone
    float colour[4];
} ModelPart;

typedef struct ModelVertex {
    short position[4]; // hundredths of a centimetre
    signed char normal[4];
    unsigned short uv[2]; // half floats
    unsigned char bones[4], weights[4];
} ModelVertex;

typedef struct ModelPicture {
    unsigned offset, size;
} ModelPicture; // a file: AVIF, PNG or JPEG

typedef struct Matrix34 {
    float m[12];
} Matrix34; // three rows of four

typedef struct Model {
    int bone_count;
    Matrix34 *undo_rest; // model space to the bone's own space, in the rest pose
    const ModelVertex *vertices;
    const unsigned *indices;
    const ModelPart *parts;
    const ModelPicture *pictures;
    const unsigned char *picture_bytes;
    int vertex_count, index_count, part_count, picture_count;
} Model;

bool model_open(Model *model, const void *bytes, size_t size); // bytes must stay in memory, 4-byte aligned
void model_close(Model *model);

Matrix34 matrix_of_bone(const Bone *t);
Matrix34 matrix_multiply(const Matrix34 *a, const Matrix34 *b);

#endif
