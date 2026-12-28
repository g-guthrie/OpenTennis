#include "scene.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { NAME = 32, PART = 16, STEPS = 12, PARTS = 24, PLAYING = 8, TEXT = 24 };

typedef enum Kind { KIND_NODE, KIND_COLOUR, KIND_MESH, KIND_TEXT } Kind;

typedef enum Prop { MOVE_X, MOVE_Y, SIZE_X, SIZE_Y, TURN, RED, GREEN, BLUE, ALPHA, SHOWS } Prop;

typedef struct Pair {
    float x, y;
} Pair;

typedef struct Place {
    Pair at, size;
    float turn;
    Pair turns_about, grows_about, turn_shift, size_shift;
} Place;

// As they lie in the file.
typedef struct FileNode {
    int parent, kind, visible;
    Place place;
    float color[4];
    int first, count; // of a mesh: its corners. of a text: half as wide as its box, and where its letters begin
    int justify;
    char name[NAME];
} FileNode;

typedef struct Clip {
    char part[PART], name[NAME];
    float seconds, speed;
    int first, count;
} Clip;

typedef struct Curve {
    int node, prop, steps, first, count;
} Curve;

typedef struct Key {
    float t, value, in_x, in_y, out_x, out_y;
} Key;

typedef struct Corner {
    float x, y, u, v;
} Corner;

typedef struct Letter {
    int code;
    float left, top, right, bottom, offset, width, advance;
    float up, tall; // where its top is above the middle of the line
} Letter;

typedef struct Node {
    Place place;
    float color[4];
    bool shows, is_off;
    char text[TEXT];
} Node; // as it is now

typedef struct Todo {
    Step step;
    const Clip *clip;
    float seconds;
} Todo;

typedef struct Part {
    char name[PART];
    Todo todo[STEPS];
    int count;
    float t;
    const Clip *loop[PLAYING];
    float loop_t[PLAYING];
    int loops;
} Part;

struct Scene {
    int nodes, clips, curves, keys, corners, indices, letters, picture_size;
    const FileNode *node;
    const Clip *clip;
    const Curve *curve;
    const Key *key;
    const Corner *corner;
    const int *index;
    const Letter *letter;
    const unsigned char *picture;
    Node *now;
    Part part[PARTS];
    int parts;
};

Scene *scene_open(const void *file, size_t size)
{
    const char *p = file;
    Scene *s;
    int i;
    if (size < 36 || memcmp(p, "TS4U", 4)) return NULL;
    s = calloc(1, sizeof *s);
    memcpy(&s->nodes, p + 4, 32);
    s->node = (const void *)(p + 36);
    s->clip = (const void *)(s->node + s->nodes);
    s->curve = (const void *)(s->clip + s->clips);
    s->key = (const void *)(s->curve + s->curves);
    s->corner = (const void *)(s->key + s->keys);
    s->index = (const void *)(s->corner + s->corners);
    s->letter = (const void *)(s->index + s->indices);
    s->picture = (const void *)(s->letter + s->letters);
    if ((size_t)(s->picture + s->picture_size - (const unsigned char *)p) != size) {
        free(s);
        return NULL;
    }
    s->now = calloc((size_t)s->nodes, sizeof *s->now);
    for (i = 0; i < s->nodes; ++i) {
        s->now[i].place = s->node[i].place;
        memcpy(s->now[i].color, s->node[i].color, sizeof s->now[i].color);
        s->now[i].shows = s->node[i].visible;
    }
    return s;
}

const unsigned char *scene_picture(const Scene *s, size_t *size)
{
    *size = (size_t)s->picture_size;
    return s->picture;
}

// ---- clips ----

static float value_at(const Scene *s, const Curve *c, float t)
{
    const Key *k = s->key + c->first, *end = k + c->count - 1;
    float along, wide, from, to, a, b;
    if (t <= k->t) return k->value;
    if (t >= end->t) return end->value;
    while (k[1].t <= t) ++k;
    if (c->steps) return k->value;
    wide = k[1].t - k->t;
    along = (t - k->t) / wide;
    from = k->out_x > 0.0f ? wide * k->out_y / k->out_x : 0.0f; // the slopes at both ends
    to = k[1].in_x > 0.0f ? wide * k[1].in_y / k[1].in_x : 0.0f;
    a = 1.0f - along;
    b = along;
    return k->value * a * a * (1.0f + 2.0f * b) + k[1].value * b * b * (1.0f + 2.0f * a) + from * a * a * b - to * a * b * b;
}

static void set_clip(Scene *s, const Clip *clip, float t)
{
    for (int i = 0; i < clip->count; ++i) {
        const Curve *c = s->curve + clip->first + i;
        const float v = value_at(s, c, t);
        Node *n = &s->now[c->node];
        switch ((Prop)c->prop) {
        case MOVE_X: n->place.at.x = v; break;
        case MOVE_Y: n->place.at.y = v; break;
        case SIZE_X: n->place.size.x = v; break;
        case SIZE_Y: n->place.size.y = v; break;
        case TURN: n->place.turn = v; break;
        case SHOWS: n->shows = v > 0.0f; break;
        default: n->color[c->prop - RED] = v; break;
        }
    }
}

static const Clip *clip_of(const Scene *s, const char *part, const char *name)
{
    const size_t length = strcspn(part, "+");
    for (int i = 0; i < s->clips; ++i)
        if (!strncmp(s->clip[i].part, part, length) && !s->clip[i].part[length] && !strcmp(s->clip[i].name, name))
            return &s->clip[i];
    return NULL;
}

// ---- scripts ----

static Part *part_of(Scene *s, const char *name)
{
    int i;
    for (i = 0; i < s->parts; ++i)
        if (!strcmp(s->part[i].name, name)) return &s->part[i];
    if (s->parts < PARTS)
        ++s->parts;
    else
        i = PARTS - 1;
    strncpy(s->part[i].name, name, PART - 1);
    return &s->part[i];
}

// What takes no time is done as soon as its turn comes.
static void go_on(Scene *s, Part *p)
{
    while (p->count) {
        const Todo now = p->todo[0];
        if (now.step == STEP_WAIT ? p->t < now.seconds : now.clip && (now.step == STEP_PLAY || now.step == STEP_BACK)) {
            const float seconds = now.step == STEP_WAIT ? now.seconds : now.clip->seconds;
            if (now.clip) set_clip(s, now.clip, now.step == STEP_BACK ? seconds - p->t : p->t);
            if (p->t < seconds) return;
        } else if (now.clip) {
            if (now.step == STEP_END) set_clip(s, now.clip, now.clip->seconds);
            if (now.step == STEP_START) set_clip(s, now.clip, 0.0f);
            if (now.step == STEP_LOOP && p->loops < PLAYING) {
                p->loop[p->loops] = now.clip;
                p->loop_t[p->loops++] = 0.0f;
            }
        }
        p->t = 0.0f;
        memmove(p->todo, p->todo + 1, (size_t)--p->count * sizeof *p->todo);
    }
}

void scene_script(Scene *s, const char *part)
{
    Part *p = part_of(s, part);
    p->count = 0;
    p->t = 0.0f;
}

void scene_stop(Scene *s, const char *part) { part_of(s, part)->loops = 0; }

static void add(Scene *s, const char *part, Todo todo)
{
    Part *p = part_of(s, part);
    if (p->count < STEPS) p->todo[p->count++] = todo;
    if (p->count == 1) go_on(s, p);
}

void scene_step(Scene *s, const char *part, Step step, const char *clip)
{
    add(s, part, (Todo){ step, clip_of(s, part, clip), 0.0f });
}

void scene_wait(Scene *s, const char *part, float seconds) { add(s, part, (Todo){ STEP_WAIT, NULL, seconds }); }

void scene_frame(Scene *s, const char *part, const char *clip, int frame)
{
    const Clip *c = clip_of(s, part, clip);
    if (c) set_clip(s, c, (float)frame / 60.0f);
}

void scene_leave_out(Scene *s, const char *node, bool is_off)
{
    for (int i = 0; i < s->nodes; ++i)
        if (!strcmp(s->node[i].name, node)) s->now[i].is_off = is_off;
}

void scene_tick(Scene *s, float seconds)
{
    for (int i = 0; i < s->parts; ++i) {
        Part *p = &s->part[i];
        for (int k = 0; k < p->loops; ++k) {
            p->loop_t[k] += seconds * p->loop[k]->speed;
            if (p->loop[k]->seconds > 0.0f) p->loop_t[k] = fmodf(p->loop_t[k], p->loop[k]->seconds);
            set_clip(s, p->loop[k], p->loop_t[k]);
        }
        if (p->count) p->t += seconds * (p->todo[0].clip ? p->todo[0].clip->speed : 1.0f);
        go_on(s, p);
    }
}

int scene_parts(Scene *s, MemoryPart *out)
{
    out[0] = (MemoryPart){ s, sizeof *s };
    out[1] = (MemoryPart){ s->now, (size_t)s->nodes * sizeof *s->now };
    return 2;
}

// ---- what is there ----

static bool is_inside(const Scene *s, int node, int root)
{
    while (node > root) node = s->node[node].parent;
    return node == root;
}

static int root_of(const Scene *s, const char *name)
{
    for (int i = 0; i < s->nodes; ++i)
        if (s->node[i].parent < 0 && !strcmp(s->node[i].name, name)) return i;
    return -1;
}

void scene_text(Scene *s, const char *part, const char *node, const char *text)
{
    int root = 0;
    while (root < s->nodes && strcmp(s->node[root].name, part)) ++root;
    for (int i = root; i < s->nodes; ++i)
        if (s->node[i].kind == KIND_TEXT && !strcmp(s->node[i].name, node) && is_inside(s, i, root)) {
            strncpy(s->now[i].text, text, TEXT - 1);
            return;
        }
}

void scene_put(Scene *s, const char *root, float x, float y)
{
    const int i = root_of(s, root);
    if (i >= 0) s->now[i].place.at = (Pair){ x, y };
}

void scene_fade(Scene *s, const char *root, float alpha)
{
    const int i = root_of(s, root);
    if (i >= 0) s->now[i].color[3] = alpha;
}

// ---- picture ----

typedef struct Flat {
    float xx, xy, yx, yy, x, y;
} Flat; // x' = xx x + xy y + x

static Pair moved(const Flat *m, float x, float y)
{
    return (Pair){ m->xx * x + m->xy * y + m->x, m->yx * x + m->yy * y + m->y };
}

static Flat flat_of(const Place *p, const Flat *up)
{
    const float c = cosf(p->turn), s = sinf(p->turn);
    const Flat in = { c * p->size.x, -s * p->size.y, s * p->size.x, c * p->size.y, 0, 0 };
    const Pair size = { p->size_shift.x + p->grows_about.x - p->turns_about.x,
        p->size_shift.y + p->grows_about.y - p->turns_about.y };
    const Pair grown = moved(&in, -p->grows_about.x, -p->grows_about.y);
    const Pair at = { p->at.x + p->turn_shift.x + p->turns_about.x + c * size.x - s * size.y + grown.x,
        p->at.y + p->turn_shift.y + p->turns_about.y + s * size.x + c * size.y + grown.y };
    const Pair place = moved(up, at.x, at.y);
    return (Flat){ up->xx * in.xx + up->xy * in.yx, up->xx * in.xy + up->xy * in.yy, up->yx * in.xx + up->yy * in.yx,
        up->yx * in.xy + up->yy * in.yy, place.x, place.y };
}

static const Letter *letter_of(const Scene *s, int code)
{
    for (int i = 0; i < s->letters; ++i)
        if (s->letter[i].code == code) return &s->letter[i];
    return s->letter;
}

// How a node is seen, with all that it hangs on.
typedef struct Seen {
    Flat place;
    float color[4];
    bool shows;
} Seen;

static int write_text(const Scene *s, const Node *n, const FileNode *f, const Seen *seen, ScreenPoint *out, int room)
{
    enum { CENTRE = 1, RIGHT = 2 };

    const float edge = (float)f->first;
    float x = 0.0f;
    int count = 0;
    for (const char *c = n->text; *c; ++c) x -= letter_of(s, f->count + *c)->advance;
    x = f->justify == CENTRE ? 0.5f * x : f->justify == RIGHT ? x + edge : -edge;
    for (const char *c = n->text; *c && count + 6 <= room; ++c) {
        static const int CORNERS[6][2] = { { 0, 0 }, { 0, 1 }, { 1, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } };
        const Letter *l = letter_of(s, f->count + *c);
        for (int i = 0; i < 6; ++i) {
            const int right = CORNERS[i][0], low = CORNERS[i][1];
            const Pair at = moved(&seen->place, x + l->offset + (float)right * l->width, l->up - (float)low * l->tall);
            ScreenPoint p = { at.x, at.y, right ? l->right : l->left, low ? l->bottom : l->top,
                { seen->color[0], seen->color[1], seen->color[2], seen->color[3] } };
            out[count++] = p;
        }
        x += l->advance;
    }
    return count;
}

int scene_draw(Scene *s, const char *root, ScreenPoint *out, int room)
{
    static Seen seen[2048];
    const Seen all = { { 1, 0, 0, 1, 0, 0 }, { 1, 1, 1, 1 }, true };
    const int only = root ? root_of(s, root) : 0;
    int count = 0;
    if (only < 0) return 0;
    for (int i = only; i < s->nodes && i < 2048; ++i) {
        const FileNode *f = &s->node[i];
        if (root && i > only && f->parent < 0) break;
        const Node *n = &s->now[i];
        const Seen *up = f->parent < 0 ? &all : &seen[f->parent];
        Seen *me = &seen[i];
        me->shows = up->shows && n->shows && (!n->is_off || (root && i == only));
        if (!me->shows) continue;
        me->place = flat_of(&n->place, &up->place);
        for (int k = 0; k < 4; ++k) me->color[k] = up->color[k] * n->color[k];
        if (me->color[3] <= 0.0f) {
            me->shows = false;
            continue;
        }
        if (f->kind == KIND_TEXT) count += write_text(s, n, f, me, out + count, room - count);
        if (f->kind != KIND_MESH || count + f->count > room) continue;
        for (int k = 0; k < f->count; ++k) {
            const Corner *c = &s->corner[s->index[f->first + k]];
            const Pair at = moved(&me->place, c->x, c->y);
            ScreenPoint p = { at.x, at.y, c->u, c->v, { me->color[0], me->color[1], me->color[2], me->color[3] } };
            out[count++] = p;
        }
    }
    return count;
}
