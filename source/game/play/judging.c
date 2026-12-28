// What each moment of the ball's way is worth to a player: how much he likes to hit it there, and how well he gets there. Each of the four
// stretches of the way (rising, falling, rising again, the last fall) keeps its best.
#include "player_parts.h"

#include <float.h>
#include <string.h>

static const float M = 0.01f; // of a cm

float likes_moment(Competitor *p, const BallMoment *at)
{
    const Forecast *w = &p->court->way;
    const WayStretch *t = &w->stretch[at->phase];
    const PlaceFacts f = place_facts(
        at->at, at->speed, p->court->ball_lift, (int)(at - w->moment), t->first, t->last, at->tick, p->court->way_from);
    p->s.speed_weighed = f.speed;
    return LIKES_PLACE[at->phase](&f);
}

static float likes(Competitor *p, int moment, int tick)
{
    const BallMoment *at = &p->court->way.moment[moment];
    return at->tick < tick ? 0.0f : likes_moment(p, at);
}

static float reaches(Competitor *p, int moment, int tick)
{
    const State *s = &p->s;
    const BallMoment *at = &p->court->way.moment[moment];
    Haste h;
    if (!haste_to(&h, s->place, p->is_far, at->at, at->tick - tick, live_busy(p->body))) return 0.0f;
    return within(rule_score_place(h.distance, h.speed), 0.0f, 1.0f);
}

static void judge_stretch(Competitor *p, Worths *w, Phase phase)
{
    const WayStretch s = p->court->way.stretch[phase];
    int best = -1, sum = 0, equals = 0;
    float most = -1.0f;
    for (int i = s.first; i != s.last + 1; ++i) {
        const float worth = w->worth[i] = w == &p->likes ? likes(p, i, p->court->tick) : reaches(p, i, p->court->tick);
        if (worth == most) {
            sum += i;
            ++equals;
        } else if (most < worth) {
            most = worth;
            best = sum = i;
            equals = 1;
        }
    }
    if (equals > 1) best = sum / equals;  // as good as each other: the one in the middle
    if (best >= 0) w->best[phase] = best; // else the one from before stays
}

static void judge_all(Competitor *p, Worths *w)
{
    if (w->count != p->court->way.count) forget_worths(w, p->court->way.count);
    if (!w->count) return;
    for (int phase = 0; phase < PHASES; ++phase) judge_stretch(p, w, (Phase)phase);
}

void judges_likes(Competitor *p) { judge_all(p, &p->likes); }

void judges_reaches(Competitor *p) { judge_all(p, &p->reaches); }

// ---- how hard the run to it is ----

// How easily he gets to the shot that has just left, where he likes it best.
float ease_of_answer(Competitor *p)
{
    const float TO_PACE = 0.6f; // metres a second, of cm a tick
    const Forecast *way = &p->court->way;
    float worth[LONGEST_WAY];
    const Worths was = p->reaches;
    memcpy(worth, p->reach, sizeof *worth * (size_t)was.count);
    judges_reaches(p);

    float ease = 1.0f;
    const int best = best_moment(&p->reaches);
    if (best >= 0) {
        const float far = spot_apart(own_view(p->s.place, p->is_far), way->moment[best].at);
        const int ticks = way->moment[best].tick - p->court->tick;
        ease = rule_difficulty(far * M, far / (float)(ticks ? ticks : 1) * TO_PACE, p->reach[best]);
    }
    memcpy(p->reach, worth, sizeof *worth * (size_t)was.count);
    p->reaches = was;
    return ease;
}

// What he finds when he gets to the ball he means to hit.
void looks_out(Competitor *p)
{
    const float TICK = 0.016666668f;
    const Court *c = p->court;
    State *s = &p->s;
    const BallMeeting *b = meeting(p);
    const int i = !c->way.count   ? -1
        : b->is                   ? b->tick - c->way.moment[0].tick
        : s->run.place != -1      ? s->run.place
        : s->run.last_place != -1 ? s->run.last_place
        : p->reaches.count        ? best_moment(&p->reaches)
                                  : -1;
    if (i < 0 || i >= c->way.count) return;
    const BallMoment m = c->way.moment[i];
    const int ticks = m.tick - c->tick;
    s->outlook.is_known = true;
    s->outlook.at = s->outlook.ball = m.at;
    s->outlook.own = s->outlook.ball_own = own_view(m.at, p->is_far);
    s->outlook.ticks = (float)ticks;
    s->outlook.speed = spot_length(m.speed);
    s->outlook.distance = spot_apart(own_view(s->place, p->is_far), spot_flat(m.at));
    s->outlook.pace = s->outlook.distance * M / ((float)(ticks ? ticks : 1) * TICK);
}

void forgets_outlook(Competitor *p) { memset(&p->s.outlook, 0, sizeof p->s.outlook); }

void awaits_outlook(Competitor *p) { p->s.outlook.ticks = FLT_MAX; } // until he has looked he seems to have all the time there is
