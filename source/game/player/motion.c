#include "motion.h"

#include "../math/spot.h"

// What stays the same all the way down through the motions of a clip.
typedef struct ClipPlays {
    const Player *who;
    int part;
    Rate *rate;
    const float *span;
    const Mix *mix;
} ClipPlays;

static void play_motion(const Motion *m, const ClipPlays *p);

void play_recording(Pose *p, int recording, float share, float lean, const float span[2])
{
    if (p->count < (int)(sizeof p->playing / sizeof *p->playing))
        p->playing[p->count++] = (Playing){ recording, share, lean, span[0], span[1] };
}

static void span_in_recording(float span[2]) // 0 to 1
{
    for (int i = 0; i < 2; ++i) span[i] = as_share(span[i]);
}

static void play_reach(const Reach *r, const Player *who, const float span[2], float share)
{
    const float still[2] = { 0.0f, 0.0f };
    play_recording(who->pose, r->base, share, 0.0f, span);
    if (!r->is_picked || who->is_replay) return;
    const float away = span[0] > r->met ? (span[0] - r->met) / (r->to - r->met) : (r->met - span[0]) / (r->met - r->from);
    const float gone = within(away, 0.0f, 1.0f);
    if (gone == 1.0f) return;
    const float here = (1.0f - gone) * share;
    for (int i = 0; i < REACHES; ++i) {
        const float s = r->share[i] * here;
        if (r->recording[i] != r->base && s > 0.01f) play_recording(who->pose, r->recording[i], s, 0.0f, still);
    }
}

static void part_of(const Part *p, const float span[2], Rate *rate, float out[2])
{
    for (int i = 0; i < 2; ++i) out[i] = span[i] * p->per_frame + p->from;
    rate->sum += rate->share * p->rate;
}

static void play_both(const Motion *a, const Motion *b, float share_of_b, const ClipPlays *p)
{
    const float share = p->rate->share;
    p->rate->share = (1.0f - share_of_b) * share;
    play_motion(a, p);
    p->rate->share = share * share_of_b;
    play_motion(b, p);
}

static void play_range(const Motion *m, const ClipPlays *p)
{
    const RangeEntry *e = m->range;
    const float at = p->mix->by[m->mixed_by];
    int i = 0;
    if (at > e[0].at) {
        if (at >= e[m->count - 1].at)
            i = m->count - 1;
        else
            while (at > e[i + 1].at) ++i;
    }
    if (at <= e[0].at || i == m->count - 1) {
        play_motion(e[i].motion, p);
        return;
    }
    const float low = e[i].at, high = e[i + 1].at, room = high - low;
    float along = 1.0f;
    if (room > 0.0f) along = (within(at, low, high) - low) / room;
    play_both(e[i].motion, e[i + 1].motion, within(along, 0.0f, 1.0f), p);
}

static void play_motion(const Motion *m, const ClipPlays *p)
{
    float at[2];
    switch (m->kind) {
    case MOTION_RECORDING:
        part_of(&m->parts[p->part], p->span, p->rate, at);
        span_in_recording(at);
        if (m->recording != NO_RECORDING) play_recording(p->who->pose, m->recording, p->rate->share, p->mix->by[1], at);
        break;
    case MOTION_REACH:
        part_of(m->parts, p->span, p->rate, at);
        if (p->who->reach->motion == m)
            play_reach(p->who->reach, p->who, at, p->rate->share);
        else if (m->recording != NO_RECORDING)
            play_recording(p->who->pose, m->recording, p->rate->share, p->mix->by[1], at);
        break;
    case MOTION_PAIR: {
        const float by = p->mix->by[m->mixed_by];
        if (by == 0.0f)
            play_motion(m->of[0], p);
        else if (by == 1.0f)
            play_motion(m->of[1], p);
        else
            play_both(m->of[0], m->of[1], by, p);
        break;
    }
    case MOTION_RANGE: play_range(m, p); break;
    case MOTION_BY_STANCE: play_motion(m->of[p->who->stance], p); break;
    }
}

void play_clip(Layer *l, const Player *who, Rate *rate, const float span[2])
{
    const Clip *c = l->clip;
    const float last = clip_length(c), skipped = last * l->phase;
    const float from = span[0] + skipped, passed = from - (span[1] + skipped);
    float at[2];
    at[0] = within(from, 0.0f, last);
    at[1] = within(at[0] - passed, 0.0f, last);
    if (c->part_count > 1) {
        l->part = 0;
        while (l->part < c->part_count - 1 && at[0] > c->parts[l->part]) ++l->part;
    }
    rate->sum = 0.0f;
    play_motion(l->motion, &(ClipPlays){ who, l->part, rate, at, &l->mix });
}
