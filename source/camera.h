/*
 * camera.h - the camera that follows the pigeon from behind (F-17).
 * Pure C, no libogc: the PC tests run it on real flights.
 */
#ifndef CAMERA_H
#define CAMERA_H

#include "input.h"
#include "pigeon.h"

typedef struct {
    float x, y, z;                       /* point it follows, metres */
    float heading;                       /* degrees */
    float around, above;                 /* degrees, turned by the stick */
    float reach;                         /* 1, or less with a box in the way */
} camera_t;                              /* one per player */

void camera_reset(camera_t *c, const pigeon_t *p);
/* Once per frame. look turns the camera around the pigeon; in the middle the
 * camera goes back behind it. */
void camera_update(camera_t *c, const pigeon_t *p, const stick_t *look);
void camera_eye(const camera_t *c, float *x, float *y, float *z);

#endif
