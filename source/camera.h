/*
 * camera.h - the camera that follows the pigeon from behind (F-17).
 * Pure C, no libogc: the PC tests run it on real flights.
 */
#ifndef CAMERA_H
#define CAMERA_H

#include "pigeon.h"

typedef struct {
    float x, y, z;                       /* point it follows, metres */
    float heading;                       /* degrees */
} camera_t;                              /* one per player */

void camera_reset(camera_t *c, const pigeon_t *p);
void camera_update(camera_t *c, const pigeon_t *p);  /* once per frame */
void camera_eye(const camera_t *c, float *x, float *y, float *z);

#endif
