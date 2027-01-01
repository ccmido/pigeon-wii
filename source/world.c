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
    { OBJECT_TWIG, 4, -5, TWIG_LENGTH, TWIG_THICKNESS, 25 },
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
