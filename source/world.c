#include "world.h"
#include "tuning.h"

#include <math.h>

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
