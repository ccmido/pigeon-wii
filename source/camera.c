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
    c->around = c->above = 0.0f;
    c->reach = 1.0f;
}

/* reach 1 is the normal place. Closer than that it also climbs, so with a wall
 * right behind the pigeon it looks down from above. */
static void eye_at(const camera_t *c, float reach, float *x, float *y, float *z)
{
    const float h = (c->heading - c->around) / DEGREES_PER_RADIAN;
    const float up = atan2f(VIEW_HEIGHT, VIEW_DISTANCE)
                     + c->above / DEGREES_PER_RADIAN;
    const float length = hypotf(VIEW_HEIGHT, VIEW_DISTANCE);
    const float out = cosf(up) * length * reach;

    *x = c->x + sinf(h) * out;
    *y = c->y + fmaxf(VIEW_LOWEST, sinf(up) * length)
         + (1.0f - reach) * VIEW_CLIMB;
    *z = c->z + cosf(h) * out;
}

/* How far the camera can be before a box hides the pigeon, 0 to 1. */
static float free_reach(const camera_t *c)
{
    for (int i = 1; i <= VIEW_CHECKS; i++) {
        float x, y, z;
        eye_at(c, (float)i / VIEW_CHECKS, &x, &y, &z);
        if (world_inside_box(x, y, z, VIEW_BOX_MARGIN))
            return fmaxf(VIEW_REACH_MIN, (float)(i - 1) / VIEW_CHECKS);
    }
    return 1.0f;
}

/* It closes a part of the gap every frame, so the small jump of each flap
 * moves the pigeon on the screen and not the whole world. */
void camera_update(camera_t *c, const pigeon_t *p, const stick_t *look)
{
    const float dt = 1.0f / FRAMES_PER_SECOND;
    const bool held = look->x != 0.0f || look->y != 0.0f;
    const float rate = held ? LOOK_FOLLOW : LOOK_RETURN;

    c->x += (p->x - c->x) * CAMERA_FOLLOW * dt;
    c->z += (p->z - c->z) * CAMERA_FOLLOW * dt;
    c->y += (p->y - c->y) * CAMERA_FOLLOW_HEIGHT * dt;
    c->heading = wrap_degrees(c->heading + wrap_degrees(p->heading - c->heading)
                                           * CAMERA_FOLLOW_TURN * dt);
    c->around += (look->x * LOOK_AROUND_MAX - c->around) * rate * dt;
    c->above += (look->y * (look->y > 0.0f ? LOOK_ABOVE_MAX : LOOK_BELOW_MAX)
                 - c->above) * rate * dt;

    /* in at once, so that a wall never covers the screen; out slowly */
    const float reach = free_reach(c);
    if (reach < c->reach) c->reach = reach;
    else                  c->reach += (reach - c->reach) * LOOK_RETURN * dt;
}

void camera_eye(const camera_t *c, float *x, float *y, float *z)
{
    eye_at(c, c->reach, x, y, z);
}
