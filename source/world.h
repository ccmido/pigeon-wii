/*
 * world.h - the limits of the world (F-10). The ground is y = 0.
 */
#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>

typedef enum { OBJECT_BOX, OBJECT_GRAIN, OBJECT_TWIG } object_kind_t;

typedef struct {
    object_kind_t kind;
    float x, z;                          /* centre, on the ground */
    float width, height;                 /* metres */
    float turn;                          /* degrees */
} world_object_t;

const world_object_t *world_objects(int *count);

float world_lift_factor(float y);        /* 1, fading to 0 at the ceiling */
/* True close to the edge; heading_home then points to the centre. */
bool  world_near_edge(float x, float z, float *heading_home);
float world_clamp(float v);              /* keeps x or z inside the world */
float wrap_degrees(float a);             /* -180 to 180 */

#endif
