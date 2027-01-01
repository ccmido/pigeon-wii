/*
 * pigeon.h - the pigeon's state and simple flight, F-6 to F-11 and F-16.
 * Pure C, no libogc: the PC tests fly it with real recordings.
 *
 * x is right, y is up, and a heading of 0 looks along -z.
 */
#ifndef PIGEON_H
#define PIGEON_H

#include <stdbool.h>

typedef enum { PIGEON_GROUND, PIGEON_FLAP, PIGEON_GLIDE,
               PIGEON_DIVE, PIGEON_LAND } pigeon_mode_t;

typedef struct {
    bool  land;                          /* only obeyed close to a floor */
    float walk, turn;                    /* -1 to 1, used on the ground only */
} orders_t;                              /* for one frame */

typedef struct {
    float flap_right, flap_left;         /* strength when a flap ends, or 0 */
    float push_right, push_left;         /* the same strength, spread over the
                                            frames of the stroke */
    float tilt_right, tilt_left;         /* degrees, nose down positive */
} wings_t;

typedef struct {
    pigeon_mode_t mode;
    float x, y, z;                       /* metres, y is up */
    float heading;                       /* degrees, left is positive */
    float speed, climb;                  /* metres per second */
    float turn_left;                     /* degrees still to turn */
    float pitch, bank;                   /* degrees, for drawing: nose up and
                                            left wing down are positive */
    float pair_strength;                 /* signed flap waiting for its pair */
    int   pair_frames;                   /* frames it may still wait */
    int   since_flap;
    float floor;                         /* height of what is straight below */
    int   stroke_right, stroke_left;     /* frames since that stroke began */
    int   pushing_right, pushing_left;
    float waiting;                       /* push kept for the take-off */
    int   landing;                       /* frames since the landing began */
} pigeon_t;

void pigeon_init(pigeon_t *p);                       /* on the ground, centre */
/* once per frame */
void pigeon_update(pigeon_t *p, const wings_t *w, const orders_t *o);

#endif
