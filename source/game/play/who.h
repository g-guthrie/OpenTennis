// Who a player is: a line of players.txt, as numbers.
#ifndef GAME_WHO_H
#define GAME_WHO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum TemperOf { TEMPER_CALM, TEMPER_USUAL, TEMPER_FIERY, TEMPERS } TemperOf;

typedef struct PlayerWho {
    unsigned reaction_style, serve_style, return_style, style, backhand, behaviour;
    bool is_left, is_woman;
    int height;
    float serve, receiving, forehand, backhand_skill, volley, power, speed, stamina;
    uint32_t talent[3], computer_style;
    TemperOf temper;
    int voice; // 1 to 3
    bool grunts_on_serves, grunts_on_hard_shots, grunts_when_stretched;
} PlayerWho;

#endif
