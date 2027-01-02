#include "ground.h"
#include "tuning.h"
#include "world.h"

#include <math.h>
#include <string.h>

void ground_init(actions_t *a)
{
    memset(a, 0, sizeof *a);
    a->in_beak = a->in_feet = -1;
    a->was_on_ground = true;
}

/* How far ahead and to the side of the pigeon an item lies. */
static void from_pigeon(const pigeon_t *p, const item_t *item, float *ahead,
                        float *side)
{
    const float h = p->heading / DEGREES_PER_RADIAN;
    const float dx = item->x - p->x, dz = item->z - p->z;

    *ahead = -dx * sinf(h) - dz * cosf(h);
    *side = dx * cosf(h) - dz * sinf(h);
}

static bool is_free(const item_t *item, object_kind_t kind)
{
    return item->kind == kind && item->holder < 0 && item->back_in == 0;
}

static bool twig_ahead(const pigeon_t *p)
{
    int count;
    const item_t *items = world_items(&count);

    for (int i = 0; i < count; i++) {
        float ahead, side;
        if (!is_free(&items[i], OBJECT_TWIG)) continue;
        from_pigeon(p, &items[i], &ahead, &side);
        if (ahead > -GRAB_REACH && ahead < GRAB_AHEAD &&
            fabsf(side) < GRAB_REACH &&
            fabsf(p->y - items[i].y) < GRAB_SEE_HEIGHT)
            return true;
    }
    return false;
}

orders_t ground_orders(actions_t *a, const pigeon_t *p, const input_t *in)
{
    static const stick_t middle = { 0.0f, 0.0f };
    const bool on_ground = p->mode == PIGEON_GROUND;
    const bool z = in->held & BTN_Z;
    orders_t o = { 0 };

    if (on_ground != a->was_on_ground) a->stick_waits = true;
    a->was_on_ground = on_ground;
    if (in->stick.x == 0.0f && in->stick.y == 0.0f) a->stick_waits = false;
    const stick_t stick = a->stick_waits ? middle : in->stick;

    a->look = on_ground ? middle : stick;
    if (on_ground) {
        o.walk = stick.y;
        o.turn = stick.x;
    } else if (z && a->in_feet < 0 && !twig_ahead(p)) {
        /* A new press lands at once. Z may also be held on the way down, but
         * then it must not fight against flapping. */
        o.land = !a->z_held || p->since_flap > GLIDE_AFTER_FRAMES;
    }
    a->z_held = z;
    return o;
}

/* The closest free item of a kind within reach of a point, or -1. */
static int closest(object_kind_t kind, float x, float y, float z, float reach,
                   float height)
{
    int count, best = -1;
    const item_t *items = world_items(&count);

    for (int i = 0; i < count; i++) {
        if (!is_free(&items[i], kind)) continue;
        if (fabsf(y - items[i].y) > height) continue;
        const float away = hypotf(x - items[i].x, z - items[i].z);
        if (away < reach) {
            reach = away;
            best = i;
        }
    }
    return best;
}

static void let_go(int *held)
{
    int count;
    item_t *item;

    if (*held < 0) return;
    item = &world_items(&count)[*held];
    /* the beak may be inside a wall the pigeon stands against */
    world_push_out(&item->x, &item->z, item->y, GRAB_CLEAR);
    item->holder = -1;
    item->fall = 0.0f;
    *held = -1;
}

void ground_drop(actions_t *a)
{
    let_go(&a->in_beak);
    let_go(&a->in_feet);
}

static void carry(int held, float x, float y, float z, float turn, int player)
{
    int count;
    item_t *item;

    if (held < 0) return;
    item = &world_items(&count)[held];
    item->holder = player;
    item->x = x;
    item->y = y;
    item->z = z;
    item->turn = turn;
}

void ground_update(actions_t *a, const pigeon_t *p, const input_t *in,
                   int player)
{
    const bool on_ground = p->mode == PIGEON_GROUND;
    const float h = p->heading / DEGREES_PER_RADIAN;
    const float beak_x = p->x - sinf(h) * BEAK_AHEAD;
    const float beak_z = p->z - cosf(h) * BEAK_AHEAD;
    int count;
    item_t *items = world_items(&count);

    /* the head: a short B pecks, a long one carries */
    if (in->held & BTN_B) {
        if (a->b_frames == 0) {
            a->b_on_ground = on_ground;
            if (on_ground) a->peck_frames = PECK_MIN_FRAMES;
        }
        if (a->b_frames <= PECK_FRAMES) a->b_frames++;
        if (a->b_frames > PECK_FRAMES && a->b_on_ground && on_ground &&
            a->in_beak < 0)
            a->in_beak = closest(OBJECT_TWIG, beak_x, p->y, beak_z,
                                 TWIG_REACH, ITEM_LEVEL);
    } else {
        if (a->b_frames > 0 && a->b_frames <= PECK_FRAMES && a->b_on_ground &&
            on_ground) {
            const int grain = closest(OBJECT_GRAIN, beak_x, p->y, beak_z,
                                      BEAK_REACH, ITEM_LEVEL);
            if (grain >= 0) {
                items[grain].back_in = GRAIN_BACK_FRAMES;
                a->grains++;
            }
        }
        a->b_frames = 0;
        let_go(&a->in_beak);
    }

    /* the legs: Z holds a twig in the air */
    if (!(in->held & BTN_Z) || on_ground)
        let_go(&a->in_feet);
    else if (a->in_feet < 0 && p->mode != PIGEON_LAND)
        a->in_feet = closest(OBJECT_TWIG, p->x, p->y, p->z, GRAB_REACH,
                             GRAB_HEIGHT);

    carry(a->in_beak, beak_x, p->y + BEAK_HEIGHT, beak_z, p->heading, player);
    carry(a->in_feet, p->x, p->y + FEET_ITEM_HEIGHT, p->z, p->heading + 90.0f,
          player);

    /* for drawing */
    if (a->peck_frames > 0) a->peck_frames--;
    const bool head_down = on_ground && a->in_beak < 0 &&
                           (a->peck_frames > 0 ||
                            (a->b_frames > 0 && a->b_on_ground));
    a->peck += ((head_down ? 1.0f : 0.0f) - a->peck) * PECK_SMOOTHING;
    const float moved = on_ground ? p->speed / FRAMES_PER_SECOND : 0.0f;
    a->steps = fmodf(a->steps + moved, STEP_LENGTH * 2.0f);
    const float swing = on_ground ? fminf(1.0f, fabsf(p->speed) * 2.0f
                                                / WALK_SPEED) : 0.0f;
    a->stride += (swing - a->stride) * PECK_SMOOTHING;
}
