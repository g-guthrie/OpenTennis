#include "moments.h"

#include <float.h>

void forget_worths(Worths *w, int count)
{
    for (int i = 0; i < count; ++i) w->worth[i] = 0.0f;
    w->count = count;
    for (int p = 0; p < PHASES; ++p) w->best[p] = -1;
}

int best_moment(const Worths *w)
{
    int best = -1;
    float most = -FLT_MAX;
    for (int p = 0; p < PHASES; ++p)
        if (is_moment(w->best[p], w->count) && w->worth[w->best[p]] > most) {
            best = w->best[p];
            most = w->worth[best];
        }
    return best;
}
