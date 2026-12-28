#include "build.h"

static Spot all(float x) { return (Spot){ x, x, x }; }

static void scale_bones(Spot *stretch, const short *hangs_on, int count, const BoneScale *s, int n, float size)
{
    for (int i = 0; i < count; ++i) stretch[i] = all(size);
    for (int k = 0; k < n; ++k) {
        if (s[k].bone < 0) continue;
        stretch[s[k].bone] = all(s[k].by);
        for (int i = 0; s[k].with_next && i < count; ++i)
            if (hangs_on[i] == s[k].bone) stretch[i] = all(s[k].by);
    }
}

static void relate_bones(Proportions *p, const short *hangs_on, int count, const Build *b)
{
    for (int i = 0; i < count; ++i) {
        const Spot own = p->stretch[i], one = hangs_on[i] < 0 ? all(1.0f) : p->stretch[hangs_on[i]];
        p->relative[i] = hangs_on[i] < 0 ? own : (Spot){ own.x / one.x, own.y / one.y, own.z / one.z };
        p->inverse[i] = (Spot){ 1.0f / own.x, 1.0f / own.y, 1.0f / own.z };
    }
    p->stretch[b->racket] = all(p->size); // the racket is as large as the whole player
    p->inverse[b->racket] = all(1.0f / p->size);
}

static void set_proportions(Proportions *p, const BodyAsked *a, const Figure *f, const Build *b)
{
    p->size = f->size;
    scale_bones(p->stretch, a->hangs_on, a->bones, f->scale, f->count, f->size);
    if (a->own.bone >= 0) {
        Spot *s = &p->stretch[a->own.bone];
        *s = (Spot){ s->x * a->own.by.x, s->y * a->own.by.y, s->z * a->own.by.z };
    }
    relate_bones(p, a->hangs_on, a->bones, b);
}

int build_body(Proportions *p, const BodyAsked *a, const Build *b)
{
    int at = 0;
    while (at < a->figures - 1 && a->height > a->figure[at].tallest) ++at;
    set_proportions(p, a, &a->figure[at], b);
    return at;
}
