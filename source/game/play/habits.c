// How the computer makes up his mind: he draws one of his plays (rules/computer.h). The better one suits the moment and the more he
// likes it, the likelier it is.
#include "player_parts.h"
#include "../move/dice.h"
#include "../rules/computer.h"
#include "search.h"

static float draws(Competitor *p, float most) { return random_between(&p->court->dice, 0.0f, most); }

static void draws_chances(Competitor *p)
{
    p->brain.chance_a = draws(p, 1.0f);
    p->brain.chance_b = draws(p, 1.0f);
}

static float weight_of(Competitor *p, const Liking *l)
{
    draws_chances(p);
    if (l->play->not_at_a_smash && p->s.swing.kind == SWING_FATALITY) return 0.0f;
    return at_least(l->much + (l->play->suits ? l->play->suits(&p->among) : 0.0f), 0.0f);
}

static const Play *picks(Competitor *p, const Liking *list)
{
    float weight[MOST_LIKINGS], sum = 0.0f;
    for (int i = 0; list[i].play; ++i) sum += weight[i] = weight_of(p, &list[i]);
    float drawn = draws(p, sum);
    for (int i = 0; list[i].play; ++i) {
        if (drawn > 0.0f && drawn < weight[i]) return list[i].play;
        drawn -= weight[i];
    }
    return list[0].play;
}

void decides_by_habit(Competitor *p, const Liking *list)
{
    const Play *play = picks(p, list);
    draws_chances(p);
    if (play->serve)
        p->brain.serve = play->serve(&p->among);
    else
        p->brain.shot = play->shot(&p->among);
}

void waits_by_habit(Competitor *p)
{
    draws_chances(p);
    p->brain.wait = p->brain.style->waits(&p->among);
}
