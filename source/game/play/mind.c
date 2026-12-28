// What a player attends to: the serve, his aim, where to wait, and a ball to play. The action he is in says which of these (acts.h).
#include "player_parts.h"

static void sets_out_what_he_meets(Competitor *p) // what the swing knows of the meeting is the match's
{
    BallMeeting *b = meeting(p);
    b->is = p->s.swing.will_hit;
    b->at = p->s.swing.contact_at;
    live_expects(p->body, b->is, b->at, b->tick);
}

void mind_starts(Competitor *p, MindPart part)
{
    player_looks(p);
    switch (part) {
    case MIND_SERVES: begins_serving(p); break;
    case MIND_AIMS: swing_aims(p, true); break;
    case MIND_WAITS:
        wait_begins(p);
        if (!p->is_human) p->brain.follows_shot = p->s.swing.kind == SERVE_AND_VOLLEY || p->s.swing.kind == SERVES_AND_COMES;
        break;
    case MIND_RECEIVES:
        swing_begins(p);
        sets_out_what_he_meets(p);
        break;
    case MIND_PARTS: break;
    }
}

void mind_stops(Competitor *p, MindPart part)
{
    player_looks(p);
    switch (part) {
    case MIND_SERVES: leaves_serving(p); break;
    case MIND_AIMS: swing_aims(p, false); break;
    case MIND_WAITS: wait_ends(p); break;
    case MIND_RECEIVES:
        swing_ends(p);
        sets_out_what_he_meets(p);
        break;
    case MIND_PARTS: break;
    }
}

static bool is_to_run(Competitor *p, MindPart part) // each once in a tick
{
    if (!p->acts.users[part] || p->acts.has_run[part]) return false;
    return p->acts.has_run[part] = true;
}

void mind_runs(Competitor *p)
{
    State *s = &p->s;
    s->signal[SIGNAL_TURNED_BACK] = s->pad.turned_back;
    s->signal[SIGNAL_TURNED_TO_NET] = s->pad.turned_to_net;
    player_looks(p);
    const bool is_serving = is_to_run(p, MIND_SERVES);
    if (is_serving) asks_for_serve(p);
    if (!p->has_aimed && p->swing.aims) {
        p->has_aimed = true;
        swing_goes_on_aiming(p);
    }
    player_looks(p);
    if (is_serving) serves(p);
    if (is_to_run(p, MIND_WAITS)) wait_tick(p, !p->is_human && !p->court->lab.is_on);
    if (is_to_run(p, MIND_RECEIVES)) {
        swing_goes_on(p);
        p->acts.asks_nothing |= takes_step_asked_for(p);
        sets_out_what_he_meets(p);
    }
}
