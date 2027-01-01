/*
 * player.h - everything that belongs to one player (N-4).
 */
#ifndef PLAYER_H
#define PLAYER_H

#include "flap.h"
#include "input.h"
#include "pigeon.h"
#include "render.h"

typedef struct {
    int      chan;
    bool     active;
    input_t  in;
    flap_t   right, left;                /* Wii Remote, Nunchuk */
    wings_t  wings;                      /* what the hands did this frame */
    pigeon_t pigeon;
    view_t   view;
    region_t region;
} player_t;

#endif
