// A player's body, tick by tick. How it is made is in live_open.c, what can be seen of it in live_shows.c.
#include "live_parts.h"

#include <string.h>

#include "library.h"
#include "../names.h"

// ---- what is known about him ----

void live_knows(Live *p, const Facts *facts, const SwingWish *swing)
{
    p->choosing.facts = *facts;
    p->planner.wish = *swing;
}

void live_pace(Live *p, Pace pace) { p->body.pace = pace; }

void live_will_stand(Live *p, const bool wide[2], bool far_back, bool at_net, bool not_at_net)
{
    const bool is[MOODS] = { wide[0], wide[1], far_back, at_net, not_at_net };
    memcpy(p->choosing.moods, is, sizeof is);
}

void live_twists(Live *p, float much) { p->body.correct.twist = much; }

Choosing *live_choosing(Live *p) { return &p->choosing; }

Following *live_looks(Live *p) { return &p->following; }

// ---- a tick ----

void live_expects(Live *p, bool is_held, Spot ball, int tick)
{
    p->is_held = is_held;
    p->meets_at = ball;
    p->meets_tick = tick;
    p->body.leans = !is_held;
}

void live_may_frame(Live *p, bool may) { p->may_frame = may; }

bool live_was_lowered(Live *p)
{
    const bool was = p->was_lowered;
    p->was_lowered = false;
    return was;
}

static Ahead all_layers(const Live *p)
{
    const Performer *b = &p->body;
    return (Ahead){ b->t.layers, b->t.count, &b->who, &b->pace, b->leans, &b->ground };
}

static SwingLimits limits_of(const Live *p, const Clip *swing)
{
    const Tables *t = &p->stage->t;
    const Motion *m = swing->motion;
    Tag jump = { 0, 0 };
    find_tag(t->tags, t->tag_groups, NAME_PROPERTIES, NAME_WOOD_UP_COMPLIANT, &jump);
    const bool reaches = m->kind == MOTION_REACH;
    return (SwingLimits){ .room = reaches ? &t->rooms[m->meets + p->stance] : NULL,
        .fixed = m->kind == MOTION_RECORDING ? &t->spots[swing->swing + p->stance] : NULL,
        .is_calm = is_calm_swing(&t->lib, swing),
        .jumps = t->jumps_always || (swing->tags[jump.word] & jump.bit),
        .may_frame = p->may_frame,
        .ceiling = p->reach.is_picked && reaches ? t->infos[m->meets + p->stance].ceiling : 500.0f,
        .mirror = p->mirror };
}

// The nearest spot the swing can reach is found, and what the arm cannot do the feet have to.
static void bend_to_ball(Live *p)
{
    Performer *b = &p->body;
    const Clip *swing = newest_layer(&b->t)->clip;
    const Ahead with = all_layers(p);
    p->meeting = where_to_meet(
        swing, p->stage->t.spots, p->stance, swing->racket, p->mirror, p->meets_at, p->planner.ball.is_far, p->meets_tick);
    foresee_meeting(&b->t, &with, &p->meeting, b->place.at, (int)b->tick, &p->way);
    const SwingLimits limits = limits_of(p, swing);
    p->was_lowered |= bend_way(&p->meeting, &limits, &p->way, &p->mix);
    if (limits.room)
        for (int i = 0; i < REACHES; ++i) {
            p->reach.recording[i] = p->mix.recording[i];
            p->reach.share[i] = p->mix.share[i];
        }
    b->meeting.contact_tick = p->meets_tick;
}

static void steer_to(Live *p, Spot landing)
{
    p->body.standing.landing = landing;
    p->body.place.lands_next = true;
    p->body.place.lands = false;
}

void live_bends_way(Live *p)
{
    const Layer *l = newest_layer(&p->body.t);
    if (l && p->met_serial != p->choosing.s.next_serial) {
        if (l->clip->swing != NO_SWING) {
            p->body.place.lands = p->body.place.lands_next = false; // no step is waited for any more
            if (p->is_held && p->meets_tick > (int)p->body.tick) bend_to_ball(p);
        } else if (l->why.asked == NAME_IN_POSITIONING) {
            steer_to(p, p->landing);
        }
    }
    p->met_serial = p->choosing.s.next_serial;
}

static void look_ahead(Live *p)
{
    const Ahead with = all_layers(p);
    p->way_count = ways_ahead(&p->body.t, &with, p->spare, p->ways, MOST_WAYS);
}

static void steer(Live *p)
{
    Performer *b = &p->body;
    const int last = b->t.count - 1;
    Spot at[MOST_STEPS];
    WayAhead w = { 0 };
    if (last < MOST_WAYS) {
        const FeetAhead *f = &p->ways[last];
        for (int i = 0; i < f->count; ++i) at[i] = (Spot){ f->at[i].side, 0.0f, f->at[i].ahead };
        w = (WayAhead){ at, f->clocks, f->count };
    }
    steer_to_landing(&b->place, &b->standing, &b->t, &w);
}

static void hold(Live *p)
{
    const Tables *t = &p->stage->t;
    const Performer *b = &p->body;
    const Holder h = { &b->t, &t->toss, &b->ground, placed_bones(&p->bones), t->spots, p->stance, p->mirror, b->place.at, false,
        NULL };
    hold_ball(&p->ball, &h, &p->ball_at);
}

static void play(Live *p)
{
    Performer *b = &p->body;
    // The swing that has to meet a ball is known to the clock too.
    b->meeting.first_tick = (uint32_t)p->way.first_tick;
    b->meeting.last_tick = (uint32_t)p->meeting.tick;
    b->meeting.contact = p->meeting.clock;
    b->meeting.hurry = p->way.speed_up;
    if (!b->t.count) return;
    play_tick(b);
    p->meeting.clock = b->meeting.contact;
    const Way way = { b->meeting.first_tick, b->meeting.last_tick, p->way.at };
    move_player(&b->place, &b->standing, b->tick, &b->travel, &way);
    hold(p);
    look_ahead(p);
    steer(p);
}

void live_play(Live *p)
{
    live_bends_way(p);
    p->clock_before = p->body.t.now;
    play(p);
    ++p->body.tick;
}

void live_put(Live *p, float x, float z)
{
    p->body.place.at.x = x;
    p->body.place.at.z = z;
}

// ---- a swing at the ball ----

void live_new_ball(Live *p, const LiveBall *ball)
{
    BallArcs *b = &p->planner.ball;
    *b =
        (BallArcs){ .falls_first = ball->falls_first, .is_far = ball->is_far, .bounces = { ball->bounces[0], ball->bounces[1] } };
    int used = 0;
    for (int i = 0; i < ball->count && i < MOST_ARCS; ++i) {
        const int n = ball->pieces[i].last - ball->pieces[i].first + 1;
        if (n < 1) continue;
        if (used + n > BALL_POINTS) break;
        memcpy(p->ball_points + used, ball->way + ball->pieces[i].first, (size_t)n * sizeof *ball->way);
        b->arcs[b->count++] = (BallArc){ p->ball_points + used, n };
        used += n;
    }
    forget_plans(&p->planner);
}

void live_no_ball(Live *p)
{
    p->planner.ball.count = 0;
    forget_plans(&p->planner);
}

void live_wishes(Live *p)
{
    if (p->planner.ball.count) list_swings(&p->planner);
}

int live_tries(Live *p, bool latest, int within, bool only_looks)
{
    if (!p->planner.ball.count || !p->body.t.count) return -1;
    SwingPlan plan;
    const int wait = plan_swing(&p->planner, latest, within, only_looks, &plan);
    if (plan.change.clip) {
        p->choosing.swing = plan.change;
        p->swing = plan.change.clip;
        p->contact = plan.contact;
    }
    return wait;
}

void live_spends_swing(Live *p) { p->swing = NULL; }

int live_contact(const Live *p) { return p->contact; }

unsigned live_swing_word(const Live *p, TagSort sort)
{
    const TagGroup *g = &p->stage->t.tags[sort];
    for (int k = 0; p->swing && k < g->count; ++k)
        if (p->swing->tags[sort] >> k & 1) return g->tags[k];
    return 0;
}

void live_racket_fan(const Live *p, float *from, float *to)
{
    *from = p->swing ? p->swing->fan[0] : 0.0f;
    *to = p->swing ? p->swing->fan[1] : 0.0f;
}

// ---- a last step, and a swing at nothing ----

bool live_plants(Live *p, bool is_miss, const PlantWish *w, int *until)
{
    const Tables *t = &p->stage->t;
    const Performer *b = &p->body;
    const PlantView with = { p->ways, MOST_WAYS, b->place.at, (int)b->tick, t->spots, p->stance, &b->ground, p->mirror };
    Planted step;
    p->landing = (Spot){ w->target.x, 0.0f,
        w->target.z }; // also when there is none: a step that is under way goes there from now on
    if (!b->t.count || !find_planted(&p->choosing, is_miss ? &t->misses : &t->last_steps, w, &with, &step)) return false;
    p->choosing.step = (PlannedChange){ .clip = step.clip, .layer = step.layer, .leave = step.leave, .enter = step.enter };
    *until = step.tick;
    return true;
}

// ---- the serve ----

void live_give_ball(Live *p) { p->ball.is_given = true; }

void live_struck(Live *p) { p->ball.is_struck = true; }

LiveToss live_toss(const Live *p) { return (LiveToss){ p->ball_at, p->ball.contact }; }

unsigned live_serve_clip(const Live *p) { return p->ball.serve; }

void live_ticks_to(const Live *p, int to[8]) { memcpy(to, p->ball.ticks_to, sizeof p->ball.ticks_to); }
