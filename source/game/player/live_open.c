// Making the players' bodies, from the tables and the recordings that both share.
#include "live_parts.h"

#include <stdlib.h>
#include <string.h>

#include "library.h"

// ---- what both players share ----

LiveStage *live_stage_open(LiveFiles f, unsigned seed)
{
    LiveStage *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    if (!tables_open(&s->t, f.moves, f.moves_size)) {
        live_stage_close(s);
        return NULL;
    }
    s->rests = calloc((size_t)s->t.lib.rest_count + 1, sizeof *s->rests);
    s->dice = (Random){ seed, seed * 1664525u + 1013904223u };
    if (!s->rests || !shelf_open(&s->shelf, &s->t, f.recordings)) {
        live_stage_close(s);
        return NULL;
    }
    BodyRules *b = &s->t.body;
    b->head.bone = bone_named(s->shelf.names, s->shelf.skeleton.count, b->head_bone);
    b->head.rest_on = bone_named(s->shelf.names, s->shelf.skeleton.count, b->neck);
    return s;
}

void live_stage_filled(LiveStage *s, size_t size) { shelf_filled(&s->shelf, size); }

void live_stage_close(LiveStage *s)
{
    if (!s) return;
    shelf_close(&s->shelf);
    tables_close(&s->t);
    free(s->rests);
    free(s);
}

void live_point_begins(LiveStage *s)
{
    for (int i = 0; i < s->t.lib.rest_count; ++i)
        if (s->rests[i] > 0) --s->rests[i];
}

// ---- one player ----

static void give_bones(Live *p)
{
    const Shelf *s = &p->stage->shelf;
    p->skeleton = s->skeleton;
    memcpy(p->hangs_on, s->skeleton.hangs_on, sizeof *p->hangs_on * (size_t)s->skeleton.count);
    p->skeleton.hangs_on = p->hangs_on; // the racket goes from hand to hand in it
    p->bones = (Bones){ &p->skeleton, p->own, p->placed, p->bone_state, false, false };
    bones_to_rest(&p->bones);
}

// Returns how much larger he is than the one who was recorded.
static float give_proportions(Live *p, LiveWho who)
{
    const Tables *t = &p->stage->t;
    const Shelf *s = &p->stage->shelf;
    Figure figures[MOST_FIGURES];
    BoneScale scales[MOST_FIGURES][MOST_SCALES];
    const int count = figures_of(t, who.is_woman, s->names, s->skeleton.count, figures, scales);
    const BodyAsked asked = { p->hangs_on, p->skeleton.count, figures, count, who.height,
        { t->body.head.rest_on, { 1.0f, 1.0f, 1.0f } } };
    Proportions is = { 1.0f, p->stretch, p->relative, p->inverse };
    p->stance = build_body(&is, &asked, &s->build);
    p->shape = (Shape){ p->stretch, p->relative };
    return is.size;
}

static Correct corrections_for(Live *p)
{
    const Shelf *s = &p->stage->shelf;
    const BodyRules *b = &p->stage->t.body;
    const int bones = s->skeleton.count;
    return (Correct){ .build = &s->build,
        .shape = &p->shape,
        .follow = &b->head,
        .following = &p->following,
        .is_left = p->mirror < 0.0f,
        .hips = bone_named(s->names, bones, b->hips),
        .feet = { bone_named(s->names, bones, b->feet[0]), bone_named(s->names, bones, b->feet[1]) },
        .ground = b->ground,
        .most_lift = b->most_lift };
}

static void give_performer(Live *p, float size)
{
    const Tables *t = &p->stage->t;
    Performer *b = &p->body;
    b->t.layers = p->layers;
    b->t.step = 1.0f;
    b->who = (Player){ p->stance, false, &p->reach, &b->pose };
    b->pace = (Pace){ 1.0f, 1.0f, 1.0f, 1.0f };
    b->leans = true;
    b->overlays.most = 3;
    b->body = &p->bones;
    b->skeleton = &p->skeleton;
    b->correct = corrections_for(p);
    b->ground = (Ground){ t->recordings, t->path, size, p->mirror };
    b->recordings = p->stage->shelf.recordings;
    b->standing.drift.ticks_left = -1;
    b->tempo = t->tempo;
    b->is_left = p->mirror < 0.0f;
    b->own_clock = t->own_clock;
}

static void give_choices(Live *p, LiveWho who, float size)
{
    const Tables *t = &p->stage->t;
    const Performer *b = &p->body;
    for (int i = 0; i < MOST_WAYS; ++i) p->ways[i] = (FeetAhead){ p->steps[i], p->clocks[i], 0, MOST_STEPS };

    Choosing *c = &p->choosing;
    c->s = (Starting){ .t = &p->body.t,
        .rules = &t->change,
        .reach = &p->reach,
        .infos = t->infos,
        .stance = p->stance,
        .to_contact = t->to_contact };
    c->lib = &t->lib;
    c->setup = who.is_woman;
    c->dice = &p->stage->dice;
    c->rests = p->stage->rests;

    Planner *w = &p->planner;
    w->tables = t;
    w->t = &b->t;
    w->tick = &b->tick;
    w->ahead = p->ways;
    w->most_ahead = MOST_WAYS;
    w->place = &b->place.at;
    w->stance = p->stance;
    w->size = size;
    w->mirror = p->mirror;
    w->is_left = who.is_left;
    forget_plans(w);
}

Live *live_open(LiveStage *s, LiveWho who)
{
    Live *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    p->stage = s;
    p->mirror = who.is_left ? -1.0f : 1.0f;
    give_bones(p);
    const float size = give_proportions(p, who);
    give_performer(p, size);
    give_choices(p, who, size);
    p->ball_hand = who.is_left ? s->shelf.build.hand_right : s->shelf.build.hand_left;
    p->way = (WayToMeeting){ p->way_at, 0, -1, 0.0f };
    empty_hand(&p->ball, p->ball_hand);
    return p;
}

void live_close(Live *p) { free(p); }

int live_parts(Live *p, MemoryPart *out)
{
    out[0] = (MemoryPart){ p, sizeof *p };
    return 1;
}

int live_stage_parts(LiveStage *s, MemoryPart *out)
{
    out[0] = (MemoryPart){ &s->dice, sizeof s->dice };
    out[1] = (MemoryPart){ s->rests, (size_t)s->t.lib.rest_count * sizeof *s->rests };
    return 2;
}

void live_restart(Live *p, float x, float z, int tick)
{
    Performer *b = &p->body;
    b->t.count = 0;
    b->t.end = b->t.now = 0.0f;
    b->t.step = 1.0f;
    b->tick = (uint32_t)tick;
    b->place = (Place){ .at = { x, 0.0f, z } };
    b->standing.drift = (Drift){ .ticks_left = -1 };
    b->correct.twist = 0.0f;
    p->following = (Following){ 0 };
    p->meeting = (Encounter){ 0 };
    p->way.first_tick = -1;
    p->met_serial = p->choosing.s.next_serial;
    p->is_held = false;
    p->swing = NULL;
    p->contact = -1;
    empty_hand(&p->ball, p->ball_hand);
    live_no_ball(p);
}
