#include "flap.h"
#include "tuning.h"

#include <math.h>
#include <string.h>

static float wrap_degrees(float a)
{
    while (a > 180.0f)  a -= 360.0f;
    while (a < -180.0f) a += 360.0f;
    return a;
}

void flap_init(flap_t *f, const flap_params_t *defaults)
{
    memset(f, 0, sizeof *f);
    f->params = *defaults;
}

void flap_reset(flap_t *f)
{
    f->level = f->valley = f->peak = f->impulse = 0.0f;
    f->in_stroke = false;
    f->rest_left = 0;
    f->calm_frames = 0;
}

/* Tilt is only readable while the hand is calm; during a stroke the last
 * good value is kept. */
static void update_tilt(flap_t *f, gvec_t g, float magnitude)
{
    if (fabsf(magnitude - 1.0f) > TILT_CALM_G) {
        f->calm_frames = 0;
        return;
    }
    if (f->calm_frames < TILT_CALM_FRAMES) {
        f->calm_frames++;
        return;
    }
    const float now = atan2f(g.y, g.z) * DEGREES_PER_RADIAN;
    f->tilt = wrap_degrees(f->tilt + TILT_SMOOTHING
                                     * wrap_degrees(now - f->tilt));
}

float flap_update(flap_t *f, gvec_t g)
{
    const float magnitude = sqrtf(g.x * g.x + g.y * g.y + g.z * g.z);
    const float effort = magnitude > 1.0f ? magnitude - 1.0f : 0.0f;

    update_tilt(f, g, magnitude);
    f->level += FLAP_SMOOTHING * (effort - f->level);
    if (f->rest_left > 0) f->rest_left--;

    if (!f->in_stroke) {
        if (f->level < f->valley) f->valley = f->level;
        /* Rising from the last valley, not only from zero: in fast flapping
         * the hand never comes to rest between two flaps. */
        if (f->rest_left > 0 || f->level <= f->params.threshold ||
            f->level <= f->valley + FLAP_RISE)
            return 0.0f;
        f->in_stroke = true;
        f->peak = f->level;
        f->impulse = 0.0f;
    }

    f->impulse += effort / FRAMES_PER_SECOND;
    if (f->level > f->peak) f->peak = f->level;
    if (f->level >= f->peak * FLAP_END_RATIO) return 0.0f;

    f->in_stroke = false;
    f->valley = f->level;
    f->rest_left = f->params.rest_frames;
    f->count++;
    f->last_strength = f->impulse / f->params.strength_ref;
    return f->last_strength;
}

void flap_set_level(flap_t *f) { f->tilt_zero = f->tilt; }

float flap_tilt(const flap_t *f) { return wrap_degrees(f->tilt - f->tilt_zero); }
