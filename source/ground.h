/*
 * ground.h - what the legs (Z), the head (B) and the stick do: landing,
 * walking, pecking, carrying and grabbing. F-11 to F-15. Pure C.
 */
#ifndef GROUND_H
#define GROUND_H

#include <stdbool.h>

#include "input.h"
#include "pigeon.h"

typedef struct {
    int     grains;                      /* eaten */
    int     b_frames;                    /* how long B is held */
    bool    b_on_ground;                 /* this press began on the ground */
    bool    z_held;
    int     in_beak, in_feet;            /* item number, or -1 */
    int     peck_frames;                 /* the head stays down this long */
    float   peck;                        /* 0 to 1, for drawing the head */
    float   steps;                       /* distance walked, for the legs */
    float   stride;                      /* 0 to 1, how much the legs swing */
    stick_t look;                        /* the stick, when it is the camera's */
    bool    stick_waits;                 /* until it is let go: after landing
                                            or take-off it changes its job */
    bool    was_on_ground;
} actions_t;                             /* one per player */

void     ground_init(actions_t *a);
void     ground_drop(actions_t *a);       /* whatever it carries */
/* Each frame: the orders first, then pigeon_update, then ground_update. */
orders_t ground_orders(actions_t *a, const pigeon_t *p, const input_t *in);
void     ground_update(actions_t *a, const pigeon_t *p, const input_t *in,
                       int player);

#endif
