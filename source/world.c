#include "world.h"
#include "tuning.h"

#include <math.h>

#define BOX(x, z, width, height, turn) \
    { OBJECT_BOX, x, z, width, height, turn }
#define GRAIN(x, z, turn) \
    { OBJECT_GRAIN, x, z, GRAIN_WIDTH, GRAIN_HEIGHT, turn }
#define GRAINS(x, z) \
    GRAIN(x, z, 0), GRAIN(x + 0.7f, z + 0.3f, 40), \
    GRAIN(x - 0.5f, z + 0.8f, 80), GRAIN(x + 0.2f, z - 0.9f, 120), \
    GRAIN(x - 0.9f, z - 0.4f, 20)

#define TWIG(x, z, turn) \
    { OBJECT_TWIG, x, z, TWIG_LENGTH, TWIG_THICKNESS, turn }

/* The same world every time (F-18). The pigeon starts at 0, 0 looking at -z,
 * and no box stands within START_CLEAR_RADIUS of it. */
static const world_object_t OBJECTS[] = {
    BOX(-14, -28, 4, 3, 10),
    BOX(20, -36, 4, 3, 30),
    BOX(-30, 18, 4, 3, 0),
    BOX(60, 40, 4, 3, 50),
    BOX(-80, -60, 4, 3, 20),
    BOX(26, -62, 8, 8, 15),
    BOX(-40, -50, 8, 8, 40),
    BOX(45, 2, 8, 8, 0),
    BOX(-70, 70, 8, 8, 25),
    BOX(120, -30, 8, 8, 60),
    BOX(-26, -95, 12, 15, 20),
    BOX(70, -90, 12, 15, 0),
    BOX(-110, -10, 12, 15, 35),
    BOX(90, 110, 12, 15, 10),
    BOX(-60, 160, 12, 15, 45),
    BOX(170, 60, 12, 15, 15),
    BOX(30, -150, 16, 25, 30),
    BOX(-130, -130, 16, 25, 0),
    BOX(150, -140, 16, 25, 20),
    BOX(-170, 90, 16, 25, 40),
    BOX(40, 200, 16, 25, 10),
    BOX(-60, -220, 20, 40, 15),
    BOX(200, -210, 20, 40, 0),
    BOX(-220, -60, 20, 40, 30),
    GRAINS(-3, -8), GRAINS(4, -15), GRAINS(-7, 5),
    GRAINS(-20, -38), GRAINS(34, -20), GRAINS(70, -60),
    TWIG(4, -5, 25), TWIG(-12, -18, 70), TWIG(38, -38, 10),
    TWIG(-55, 20, 120), TWIG(85, 85, 45),
};

const world_object_t *world_objects(int *count)
{
    *count = sizeof OBJECTS / sizeof OBJECTS[0];
    return OBJECTS;
}

float wrap_degrees(float a)
{
    while (a > 180.0f)  a -= 360.0f;
    while (a < -180.0f) a += 360.0f;
    return a;
}

#define OBJECT_COUNT ((int)(sizeof OBJECTS / sizeof OBJECTS[0]))
static item_t items[OBJECT_COUNT];
static int    item_count;

void world_reset_items(void)
{
    item_count = 0;
    for (int i = 0; i < OBJECT_COUNT; i++) {
        const world_object_t *o = &OBJECTS[i];
        if (o->kind == OBJECT_BOX) continue;
        items[item_count++] = (item_t){ .kind = o->kind, .x = o->x, .z = o->z,
                                        .turn = o->turn, .holder = -1 };
    }
}

item_t *world_items(int *count)
{
    *count = item_count;
    return items;
}

void world_update_items(void)
{
    for (int i = 0; i < item_count; i++) {
        item_t *item = &items[i];
        if (item->back_in > 0) item->back_in--;
        if (item->holder >= 0) continue;

        const float floor = world_surface(item->x, item->z, item->y);
        if (item->y <= floor) continue;
        item->fall += GRAVITY / FRAMES_PER_SECOND;
        item->y -= item->fall / FRAMES_PER_SECOND;
        if (item->y <= floor) {
            item->y = floor;
            item->fall = 0.0f;
        }
    }
}

/* Position along the two sides of a box, from its middle. False when it is
 * too far away to matter. */
static bool in_box_space(const world_object_t *o, float x, float z, float margin,
                         float *along, float *across)
{
    const float dx = x - o->x, dz = z - o->z;
    const float far = o->width + margin;

    if (o->kind != OBJECT_BOX || fabsf(dx) > far || fabsf(dz) > far)
        return false;
    const float a = o->turn / DEGREES_PER_RADIAN;
    *along = dx * cosf(a) - dz * sinf(a);
    *across = dx * sinf(a) + dz * cosf(a);
    return true;
}

/* A pigeon is on top of a box while its feet are at its height or above, and
 * beside it otherwise: the three functions below agree on that. The top
 * reaches as far as the walls push, so there is no gap at the edge. */
float world_surface(float x, float z, float y)
{
    float top = 0.0f, u, v;

    for (int i = 0; i < OBJECT_COUNT; i++) {
        const world_object_t *o = &OBJECTS[i];
        const float half = o->width * 0.5f + PIGEON_RADIUS;
        if (o->height > top && y >= o->height - LEDGE &&
            in_box_space(o, x, z, PIGEON_RADIUS, &u, &v) &&
            fabsf(u) < half && fabsf(v) < half)
            top = o->height;
    }
    return top;
}

bool world_push_out(float *x, float *z, float y, float radius)
{
    for (int i = 0; i < OBJECT_COUNT; i++) {
        const world_object_t *o = &OBJECTS[i];
        const float half = o->width * 0.5f + radius;
        float u, v;

        if (y >= o->height - LEDGE || !in_box_space(o, *x, *z, radius, &u, &v) ||
            fabsf(u) >= half || fabsf(v) >= half)
            continue;
        if (fabsf(u) > fabsf(v)) u = copysignf(half, u);     /* nearest side */
        else                     v = copysignf(half, v);
        const float a = o->turn / DEGREES_PER_RADIAN;
        *x = o->x + u * cosf(a) + v * sinf(a);
        *z = o->z - u * sinf(a) + v * cosf(a);
        return true;
    }
    return false;
}

bool world_inside_box(float x, float y, float z, float margin)
{
    for (int i = 0; i < OBJECT_COUNT; i++) {
        const world_object_t *o = &OBJECTS[i];
        const float half = o->width * 0.5f + margin;
        float u, v;
        if (y < o->height + margin && in_box_space(o, x, z, margin, &u, &v) &&
            fabsf(u) < half && fabsf(v) < half)
            return true;
    }
    return false;
}

float world_lift_factor(float y)
{
    const float f = (WORLD_CEILING - y) / WORLD_CEILING_FADE;
    return f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
}

bool world_near_edge(float x, float z, float *heading_home)
{
    const float limit = WORLD_HALF_SIZE - WORLD_EDGE;
    if (fabsf(x) < limit && fabsf(z) < limit) return false;
    *heading_home = atan2f(x, z) * DEGREES_PER_RADIAN;
    return true;
}

float world_clamp(float v)
{
    return v > WORLD_HALF_SIZE ? WORLD_HALF_SIZE
         : v < -WORLD_HALF_SIZE ? -WORLD_HALF_SIZE : v;
}
