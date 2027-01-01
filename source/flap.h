/*
 * flap.h - finds wing beats in accelerometer readings, one detector per wing.
 * Pure C, no libogc: the PC tests run it on real recordings. F-3, F-4, F-5.
 */
#ifndef FLAP_H
#define FLAP_H

#include "input.h"

typedef struct {
    float threshold;                     /* g above gravity that starts a flap */
    float strength_ref;                  /* impulse of a normal flap, g*s */
    int   rest_frames;                   /* ignored after each flap */
} flap_params_t;

typedef struct {
    flap_params_t params;
    float    level, valley, peak;        /* smoothed g above gravity */
    float    impulse;                    /* g*s, grows during the stroke */
    float    push;                       /* strength added in this frame */
    float    pushed;                     /* and in the whole stroke so far */
    bool     in_stroke;
    int      rest_left;
    int      calm_frames;
    float    tilt, tilt_zero;            /* degrees, nose down is positive */
    gvec_t   smooth;                     /* for the drawn wing only: */
    float    angle, angle_zero;          /* rough hand angle, never frozen */
    float    pose;                       /* what flap_pose returns */
    uint32_t count;
    float    last_strength;
} flap_t;

void  flap_init(flap_t *f, const flap_params_t *defaults);
void  flap_reset(flap_t *f);             /* while disconnected: forgets the
                                            motion, keeps settings and count */
/* Once per frame. Returns 0, or the strength on the frame a flap is found;
 * 1.0 is a normal flap. Meanwhile push spreads that strength, limited to
 * FLAP_STRENGTH_MAX, over the frames of the stroke, so lift need not wait. */
float flap_update(flap_t *f, gvec_t g);
void  flap_set_level(flap_t *f);         /* the current tilt becomes 0 */
float flap_tilt(const flap_t *f);        /* -180 to 180 */
/* Angle for drawing the wing: always moves with the hand. Too rough to fly by. */
float flap_pose(const flap_t *f);

#endif
