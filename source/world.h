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

/* Grains and twigs, which can be taken. Shared by all players. */
typedef struct {
    object_kind_t kind;
    float x, y, z, turn;
    float fall;                          /* metres per second */
    int   holder;                        /* player, or -1 */
    int   back_in;                       /* frames until an eaten grain is back */
} item_t;

void    world_reset_items(void);
void    world_update_items(void);        /* once per frame: falling, regrowing */
item_t *world_items(int *count);

/* The boxes are solid. Heights are of the feet. */
float world_surface(float x, float z, float y);      /* top of what is below */
bool  world_push_out(float *x, float *z, float y, float radius);
bool  world_inside_box(float x, float y, float z, float margin);

float world_lift_factor(float y);        /* 1, fading to 0 at the ceiling */
/* True close to the edge; heading_home then points to the centre. */
bool  world_near_edge(float x, float z, float *heading_home);
float world_clamp(float v);              /* keeps x or z inside the world */
float wrap_degrees(float a);             /* -180 to 180 */

#endif
