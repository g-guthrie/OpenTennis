#include "suits.h"
#include "../math/spot.h"
#include <math.h>

bool suits(When w, const SuitSight *n, const SuitRule *k, bool has_talent)
{
    const float A_TAP = 0.15f, BACK = 450.0f;
    const float pace = at_most(n->pace[0], n->pace[1]); // the easier side
    const bool in_time = k->in_time_from < n->timing && n->timing < k->in_time_to,
               to_net = n->goes_to_net && fabsf(n->z) < k->beside_middle;
    switch (w) {
    case WHEN_PUTS_AWAY: return (n->is_human || !n->comes_in) && !to_net && n->charge > A_TAP;
    case WHEN_TO_NET: return to_net;
    case WHEN_PERFECT: return n->is_perfect;
    case WHEN_PERFECT_IN_TIME: return n->timing > k->perfect_from && !n->is_planted;
    case WHEN_FAR: return pace > k->far;
    case WHEN_VERY_FAR: return pace > k->very_far;
    case WHEN_FAR_IN_TIME: return pace > k->far && (!n->is_human || in_time);
    case WHEN_VERY_FAR_NOT_IN_TIME: return pace > k->very_far && !in_time;
    case WHEN_TOO_LATE: return n->late > k->perfect_from;
    case WHEN_FAST_BALL: return n->is_return_fast || n->is_ball_fast;
    case WHEN_INSIDE_OUT: return n->is_inside_out;
    case WHEN_DROP_SHOT: return n->is_drop_shot;
    case WHEN_FORWARD_VOLLEY: return n->x < -BACK && !n->is_slice && !n->is_drop_shot;
    case WHEN_GOOD_VOLLEY: return n->is_good_volley;
    case WHEN_BAD_VOLLEY: return !n->is_good_volley;
    case WHEN_SPECTACULAR: return n->is_spectacular;
    case WHEN_SKILLED: return has_talent;
    }
    return false;
}
