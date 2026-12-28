#include "performer.h"

static void run_clock(Performer *p, float *step)
{
    Timeline *t = &p->t;
    const Layer *last = &t->layers[t->count - 1];
    p->place.runs = t->now + *step < last->end;
    if (!p->place.runs) return;
    hurry_to_meet(&p->meeting, t, p->tick, step);
    t->now += *step;
}

// How many frames of the clips have been played.
static float play_now(Performer *p, float step)
{
    Timeline *t = &p->t;
    if (layers_cover(t->layers, t->count, t->now)) {
        const float span[2] = { t->now, t->now > 0.0f ? t->now - step : t->now };
        const float frames = play_timeline(t->layers, t->count, &p->who, &p->pace, p->leans, span);
        play_overlays(&p->overlays, t->layers, t->count, t->now, &p->pose);
        return frames;
    }
    return t->count && t->now < t->layers->begin ? t->layers->begin - t->now : 0.0f;
}

void play_tick(Performer *p)
{
    Timeline *t = &p->t;
    if (!t->count) return;
    const Plays was = { current_layer(t), current_serial(t) };
    float step = clock_step(t, p->own_clock);
    run_clock(p, &step);

    p->pose.count = 0;
    const float frames = play_now(p, step);
    lay_pose(&p->pose, p->recordings, p->body);
    const bool is_streamed = t->layers->clip->set == NO_SET;
    if (!is_streamed)
        p->travel = travel_of_pose(&p->ground, &p->pose);
    else
        p->travel = travel_of_streamed(&p->ground, p->recordings, &p->pose);
    p->correct.facing_off = p->travel.turn;
    p->correct.is_left = p->is_left;
    p->correct.place = p->place.at;
    correct_bones(&p->correct, p->skeleton, p->body);

    keep_from_drifting(&p->place, &p->standing.drift, t, was, (Plays){ current_layer(t), current_serial(t) });
    t->step = p->tempo * frames;
    drop_played(t, &p->meeting);
}
