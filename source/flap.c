#include "flap.h"
#include "tuning.h"
#include "world.h"

#include <math.h>
#include <string.h>

void flap_init(flap_t *f, const flap_params_t *defaults)
{
    memset(f, 0, sizeof *f);
    f->params = *defaults;
}

void flap_reset(flap_t *f)
{
    f->level = f->valley = f->peak = f->impulse = f->push = 0.0f;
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

/* A swinging hand hides gravity, so the beat itself moves the drawn wing:
 * down during the stroke, up after it, and otherwise it follows the hand. */
static void update_pose(flap_t *f, gvec_t g)
{
    gvec_t *s = &f->smooth;
    s->x += POSE_G_SMOOTHING * (g.x - s->x);
    s->y += POSE_G_SMOOTHING * (g.y - s->y);
    s->z += POSE_G_SMOOTHING * (g.z - s->z);
    const float length = sqrtf(s->x * s->x + s->y * s->y + s->z * s->z);
    if (length > POSE_MIN_G)
        f->angle = asinf(fmaxf(-1.0f, fminf(1.0f, s->y / length)))
                   * DEGREES_PER_RADIAN;

    const float target = f->in_stroke ? POSE_DOWN
                       : f->rest_left > 0 ? POSE_UP
                       : f->angle - f->angle_zero;
    f->pose += (f->in_stroke ? POSE_DOWN_SMOOTHING : POSE_SMOOTHING)
               * (target - f->pose);
}

static float find_stroke(flap_t *f, gvec_t g)
{
    const float magnitude = sqrtf(g.x * g.x + g.y * g.y + g.z * g.z);
    const float effort = magnitude > 1.0f ? magnitude - 1.0f : 0.0f;

    f->push = 0.0f;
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
        f->pushed = 0.0f;
    }

    f->impulse += effort / FRAMES_PER_SECOND;
    f->push = fminf(f->impulse / f->params.strength_ref, FLAP_STRENGTH_MAX)
              - f->pushed;
    f->pushed += f->push;
    if (f->level > f->peak) f->peak = f->level;
    if (f->level >= f->peak * FLAP_END_RATIO) return 0.0f;

    f->in_stroke = false;
    f->valley = f->level;
    f->rest_left = f->params.rest_frames;
    f->count++;
    f->last_strength = f->impulse / f->params.strength_ref;
    return f->last_strength;
}

float flap_update(flap_t *f, gvec_t g)
{
    const float strength = find_stroke(f, g);
    update_pose(f, g);
    return strength;
}

void flap_set_level(flap_t *f)
{
    f->tilt_zero = f->tilt;
    f->angle_zero = f->angle;
}

float flap_pose(const flap_t *f)
{
    return fmaxf(-POSE_LIMIT, fminf(POSE_LIMIT, f->pose));
}

float flap_tilt(const flap_t *f) { return wrap_degrees(f->tilt - f->tilt_zero); }
