// Everything the game goes by, out of its texts.
#include "player.h"

bool read_rules(Rules *k, const RuleFiles *f, char trouble[LONGEST_TROUBLE])
{
    *k = (Rules){ 0 };
    return read_tuning(k, f->tuning, trouble) && read_targets(k, f->targets, trouble) && read_shots(k, f->shots, trouble) &&
        read_swings(k, f->swings, trouble) && read_actions(&k->actions, &k->memory, f->actions, trouble);
}
