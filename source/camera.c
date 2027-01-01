#include "camera.h"
#include "tuning.h"
#include "world.h"

#include <math.h>

void camera_reset(camera_t *c, const pigeon_t *p)
{
    c->x = p->x;
    c->y = p->y;
    c->z = p->z;
    c->heading = p->heading;
}

/* It closes a part of the gap every frame, so the small jump of each flap
 * moves the pigeon on the screen and not the whole world. */
void camera_update(camera_t *c, const pigeon_t *p)
{
    const float dt = 1.0f / FRAMES_PER_SECOND;

    c->x += (p->x - c->x) * CAMERA_FOLLOW * dt;
    c->z += (p->z - c->z) * CAMERA_FOLLOW * dt;
    c->y += (p->y - c->y) * CAMERA_FOLLOW_HEIGHT * dt;
    c->heading = wrap_degrees(c->heading + wrap_degrees(p->heading - c->heading)
                                           * CAMERA_FOLLOW_TURN * dt);
}

void camera_eye(const camera_t *c, float *x, float *y, float *z)
{
    const float h = c->heading / DEGREES_PER_RADIAN;

    *x = c->x + sinf(h) * VIEW_DISTANCE;
    *y = c->y + VIEW_HEIGHT;
    *z = c->z + cosf(h) * VIEW_DISTANCE;
}
