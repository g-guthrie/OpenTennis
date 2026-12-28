// The dice for every choice.
#ifndef GAME_DICE_H
#define GAME_DICE_H

#include "../player/choose.h"
#include "../math/spot.h"

static inline float random_between(Random *r, float from, float to)
{
    const uint32_t x = r->a ^ (r->a >> 15), b = r->b;
    r->b = b * 69069;
    r->a = x ^ (x << 17);
    return between(from, to, within((float)(r->b ^ r->a) * 0x1p-32f, 0.0f, 1.0f));
}

#endif
