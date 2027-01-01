/*
 * pigeon.h - the pigeon's state and simple flight, F-6 to F-10.
 * Pure C, no libogc: the PC tests fly it with real recordings.
 *
 * x is right, y is up, and a heading of 0 looks along -z.
 */
#ifndef PIGEON_H
#define PIGEON_H

typedef enum { PIGEON_GROUND, PIGEON_FLAP, PIGEON_GLIDE,
               PIGEON_DIVE } pigeon_mode_t;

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
} pigeon_t;

void pigeon_init(pigeon_t *p);                       /* on the ground, centre */
void pigeon_update(pigeon_t *p, const wings_t *w);   /* once per frame */

#endif
