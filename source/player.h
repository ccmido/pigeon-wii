/*
 * player.h - everything that belongs to one player (N-4).
 */
#ifndef PLAYER_H
#define PLAYER_H

#include "input.h"
#include "render.h"

typedef struct {
    int      chan;
    bool     active;
    input_t  in;
    region_t region;
} player_t;

#endif
