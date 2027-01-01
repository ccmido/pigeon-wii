/*
 * player.h - everything that belongs to one player (N-4).
 */
#ifndef PLAYER_H
#define PLAYER_H

#include "flap.h"
#include "input.h"
#include "render.h"

typedef struct {
    int      chan;
    bool     active;
    input_t  in;
    flap_t   right, left;                /* Wii Remote, Nunchuk */
    region_t region;
} player_t;

#endif
