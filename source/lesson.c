#include "lesson.h"

#include <math.h>
#include <string.h>

static void next(lesson_t *l)
{
    l->step++;
    l->frames = 0;
}

void lesson_start(lesson_t *l)
{
    memset(l, 0, sizeof *l);
    l->step = LESSON_LEVEL;
}

bool lesson_running(const lesson_t *l)
{
    return l->step != LESSON_OFF && l->step != LESSON_DONE;
}

void lesson_stop(lesson_t *l, flap_t *right, flap_t *left)
{
    if (l->step == LESSON_FLAP) {
        right->params = l->right.before;
        left->params = l->left.before;
    }
    l->step = LESSON_OFF;
}

/* --- learning how strongly one hand flaps --- */
static void learn_begin(learn_t *l, flap_t *wing)
{
    l->found = 0;
    l->seen = wing->count;
    l->before = wing->params;
    wing->params.threshold = LEARN_THRESHOLD;
}

static void learn_look(learn_t *l, const flap_t *wing)
{
    if (wing->count == l->seen) return;
    l->seen = wing->count;
    if (l->found < LEARN_FLAPS)
        l->impulse[l->found++] = wing->last_strength
                                 * wing->params.strength_ref;
}

/* The median, so that one wild flap changes nothing. */
static float middle_of(const float *v)
{
    float s[LEARN_FLAPS];

    for (int i = 0; i < LEARN_FLAPS; i++) {
        int k = i;
        for (; k > 0 && s[k - 1] > v[i]; k--) s[k] = s[k - 1];
        s[k] = v[i];
    }
    return s[LEARN_FLAPS / 2];
}

static void learn_apply(const learn_t *l, flap_t *wing, float usual_ref)
{
    const float ref = fmaxf(EDIT_REF_MIN, fminf(EDIT_REF_MAX,
                            middle_of(l->impulse) / LEARN_FIRMNESS));
    wing->params.strength_ref = ref;
    wing->params.threshold = fmaxf(LEARN_THRESHOLD_MIN,
                                   fminf(LEARN_THRESHOLD_MAX,
                                         FLAP_THRESHOLD * ref / usual_ref));
}

/* --- the steps --- */
void lesson_update(lesson_t *l, const pigeon_t *p, const actions_t *a,
                   flap_t *right, flap_t *left)
{
    const bool on_ground = p->mode == PIGEON_GROUND;

    if (l->step == LESSON_OFF) return;
    if (l->step != LESSON_DONE) l->total++;

    switch (l->step) {
    case LESSON_LEVEL:
        l->frames = right->calm_frames >= TILT_CALM_FRAMES &&
                    left->calm_frames >= TILT_CALM_FRAMES ? l->frames + 1 : 0;
        if (l->frames < LESSON_CALM_FRAMES) break;
        flap_set_level(right);
        flap_set_level(left);
        learn_begin(&l->right, right);
        learn_begin(&l->left, left);
        next(l);
        break;
    case LESSON_FLAP:
        learn_look(&l->right, right);
        learn_look(&l->left, left);
        /* not in the middle of a stroke: its push would jump */
        if (l->right.found < LEARN_FLAPS || l->left.found < LEARN_FLAPS ||
            right->in_stroke || left->in_stroke)
            break;
        learn_apply(&l->right, right, FLAP_REF_REMOTE);
        learn_apply(&l->left, left, FLAP_REF_NUNCHUK);
        next(l);
        break;
    case LESSON_FLY:
        if (p->y >= LESSON_HEIGHT) next(l);
        break;
    case LESSON_GLIDE:
        if (p->mode == PIGEON_GLIDE) l->frames++;
        else if (p->mode != PIGEON_DIVE) l->frames = 0;
        if (l->frames >= LESSON_GLIDE_FRAMES) next(l);
        break;
    case LESSON_LAND:
        if (!on_ground) break;
        l->grains = a->grains;
        l->eaten = 0;
        next(l);
        break;
    case LESSON_PECK:
        if (a->grains < l->grains) l->grains = a->grains;   /* restarted */
        if (a->grains > l->grains) l->eaten += a->grains - l->grains;
        l->grains = a->grains;
        if (l->eaten >= LESSON_GRAINS) next(l);
        break;
    case LESSON_DONE:
        if (++l->frames >= LESSON_DONE_FRAMES) l->step = LESSON_OFF;
        break;
    case LESSON_OFF:
        break;
    }
}

words_t lesson_words(const lesson_t *l, int numbers[WORDS_NUMBERS])
{
    switch (l->step) {
    case LESSON_LEVEL: return WORDS_LEVEL;
    case LESSON_FLAP:
        numbers[0] = l->right.found;
        numbers[1] = l->left.found;
        return WORDS_FLAP;
    case LESSON_FLY:
        numbers[0] = (int)LESSON_HEIGHT;
        return WORDS_FLY;
    case LESSON_GLIDE: return WORDS_GLIDE;
    case LESSON_LAND:  return WORDS_LAND;
    case LESSON_PECK:
        numbers[0] = l->eaten;
        numbers[1] = LESSON_GRAINS;
        return WORDS_PECK;
    case LESSON_DONE:
        numbers[0] = l->total / FRAMES_PER_SECOND;
        return WORDS_DONE;
    case LESSON_OFF:
        break;
    }
    return WORDS_COUNT;
}
