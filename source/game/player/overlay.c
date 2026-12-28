#include "overlay.h"

#include "../math/spot.h"

#include <stddef.h>

static int overlay_at(const Clip *c, float phase)
{
    const int now = (int)(phase * (float)CLIP_WHOLE);
    if (!c->overlay_count) return NO_RECORDING;
    int i = 0, last = 0;
    while (i < c->overlay_count && c->overlays[i].at < now) last = i++;
    return c->overlays[last].recording;
}

static void fade_overlays(Overlays *o, int recording)
{
    const float in = 1.0f / 15.0f, out = 0.05f;
    if (recording != NO_RECORDING) {
        Overlay *weakest = NULL, *same = NULL;
        float least = 1.0f;
        for (int i = 0; i < o->count && !same; ++i) {
            Overlay *a = &o->list[i];
            if (a->recording == recording)
                same = a;
            else if (a->share < least) {
                least = a->share;
                weakest = a;
            }
        }
        if (same)
            same->share = at_most(same->share + in, 1.0f);
        else if (o->count < o->most)
            o->list[o->count++] = (Overlay){ recording, in };
        else
            *weakest = (Overlay){ recording, in };
    }
    for (int i = 0; i < o->count;) {
        Overlay *a = &o->list[i];
        if (a->recording != recording) {
            const float left = a->share - out;
            if (left <= 0.0f) {
                *a = o->list[--o->count];
                continue;
            }
            a->share = left;
        }
        ++i;
    }
}

void play_overlays(Overlays *o, const Layer *layers, int count, float now, Pose *pose)
{
    const float still[2] = { 0.0f, 0.0f };
    const int i = newest_layer_showing(layers, count, now);
    if (i == NO_LAYER) return;
    const Layer *l = &layers[i];
    fade_overlays(o, overlay_at(l->clip, clock_to_phase(l, now)));
    for (int k = 0; k < o->count; ++k) play_recording(pose, o->list[k].recording, o->list[k].share, 0.0f, still);
}
