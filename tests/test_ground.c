/*
 * Ground actions (F-11 to F-16) and solid boxes, with a scripted player who
 * steers with the real input, orders and physics code. Input is synthetic.
 */
#include "ground.h"
#include "tuning.h"
#include "world.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; \
    printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static pigeon_t    p;
static actions_t   act;
static input_t     in;
static input_raw_t raw;
static wings_t     wings;

static void frame(void)
{
    input_update(&in, &raw);
    const orders_t o = ground_orders(&act, &p, &in);
    pigeon_update(&p, &wings, &o);
    ground_update(&act, &p, &in, 0);
    world_update_items();
    CHECK(p.y >= 0 && !world_inside_box(p.x, p.y + 0.1f, p.z, 0.0f));
}
static void frames(int n) { while (n-- > 0) frame(); }

static void start(void)
{
    const input_raw_t idle = { .remote_ok = true, .nunchuk_ok = true };
    const wings_t still = { 0 };
    raw = idle;
    wings = still;
    world_reset_items();
    pigeon_init(&p);
    ground_init(&act);
    frames(5);
}

static void glide_at(float x, float y, float z, float heading)
{
    start();
    p.mode = PIGEON_GLIDE;
    p.x = x; p.y = y; p.z = z;
    p.heading = heading;
    p.speed = GLIDE_SPEED;
    p.climb = -GLIDE_SINK;
    p.since_flap = GLIDE_AFTER_FRAMES;
    p.floor = world_surface(x, z, y);
}

/* One stroke of 10 frames with each wing that is asked for. */
static void stroke(bool right, bool left, int late)
{
    for (int i = 0; i < 10 + late; i++) {
        wings.push_right = right && i < 10 ? 0.1f : 0;
        wings.push_left = left && i >= late ? 0.1f : 0;
        wings.flap_right = right && i == 9 ? 1 : 0;
        wings.flap_left = left && i == 9 + late ? 1 : 0;
        frame();
    }
    const wings_t still = { 0 };
    wings = still;
}

static void tap_b(int length)
{
    raw.held |= BTN_B;
    frames(length);
    raw.held &= ~BTN_B;
    frames(2);
}

static int count_items(object_kind_t kind, int *first)
{
    int count, n = 0;
    const item_t *items = world_items(&count);
    for (int i = count - 1; i >= 0; i--)
        if (items[i].kind == kind) { n++; *first = i; }
    return n;
}

/* Walks with the stick until the beak is over a point. */
static bool walk_to(float x, float z)
{
    for (int i = 0; i < 60 * 60; i++) {
        const float dx = x - p.x, dz = z - p.z;
        const float away = hypotf(dx, dz);
        const float off = wrap_degrees(atan2f(-dx, -dz) * DEGREES_PER_RADIAN
                                       - p.heading);
        if (fabsf(away - BEAK_AHEAD) < 0.15f && fabsf(off) < 8) {
            raw.stick.x = raw.stick.y = 0;
            frames(30);
            return true;
        }
        raw.stick.x = fmaxf(-1, fminf(1, -off / 20));
        raw.stick.y = fabsf(off) > 25 ? 0 : away < BEAK_AHEAD ? -0.6f : 0.7f;
        frame();
    }
    return false;
}

static void test_stick(void)
{
    start();
    raw.stick.x = 0.1f; raw.stick.y = -0.1f;                 /* not centred */
    frames(60);
    CHECK(p.speed == 0 && p.heading == 0);
    raw.stick.x = 0; raw.stick.y = 1;
    frames(120);
    CHECK(fabsf(p.speed - WALK_SPEED) < 0.05f && p.z < -3 && p.x == 0);
    CHECK(act.stride > 0.9f && p.mode == PIGEON_GROUND);
    raw.stick.y = 0; raw.stick.x = 1;
    frames(45);
    CHECK(p.heading < -80 && p.heading > -95);               /* turns right */
    raw.stick.x = 0;
    frames(60);
    CHECK(fabsf(p.speed) < 0.01f && act.stride < 0.05f);
    raw.stick.y = -1;
    frames(60);
    CHECK(p.speed < -0.9f);
    raw.nunchuk_ok = false;
    frame();
    CHECK(in.stick.x == 0 && in.stick.y == 0);
}

static void test_landing(void)                               /* F-11 */
{
    for (int i = 0; i < 5; i++) {
        glide_at(0, 1.0f + i * 0.24f, 0, i * 70);
        raw.held = BTN_Z;
        frames(3);
        CHECK(p.mode == PIGEON_LAND);
        raw.held = 0;
        int n = 0;
        while (p.mode != PIGEON_GROUND && n++ < 300) frame();
        CHECK(n > 20 && n < 120);
        frames(60);
        CHECK(p.mode == PIGEON_GROUND && p.y == 0 && fabsf(p.speed) < 0.1f);
    }
    glide_at(0, 5, 0, 0);                                    /* too high */
    raw.held = BTN_Z;
    frames(10);
    CHECK(p.mode == PIGEON_GLIDE);
    while (p.mode == PIGEON_GLIDE) frame();                  /* still held */
    CHECK(p.mode == PIGEON_LAND && p.y > 1.5f);

    glide_at(0, 1.9f, 0, 0);                                 /* flap cancels */
    raw.held = BTN_Z;
    frames(3);
    raw.held = 0;
    stroke(true, true, 0);
    CHECK(p.mode == PIGEON_FLAP && p.climb > 0);

    glide_at(0, 1.9f, 0, 0);               /* but not a stroke that is ending */
    wings.push_right = wings.push_left = 0.1f;
    frames(5);
    raw.held = BTN_Z;
    frames(4);
    CHECK(p.mode == PIGEON_LAND);

    glide_at(0, 1.9f, 0, 0);           /* stick held while landing: no walk */
    raw.stick.y = 1;
    raw.held = BTN_Z;
    frames(200);
    CHECK(p.mode == PIGEON_GROUND && fabsf(p.speed) < 0.1f);
    raw.stick.y = 0; frames(2);
    raw.stick.y = 1; frames(60);
    CHECK(p.speed > 1.5f);
}

static void test_takeoff(void)                               /* F-16 */
{
    for (int late = 0; late <= TAKEOFF_PAIR_FRAMES; late += 3) {
        start();
        stroke(true, true, late);
        CHECK(p.mode == PIGEON_FLAP && p.y > 0);
        CHECK(p.climb > 1.2f);           /* the waiting push is not lost */
    }
    start();
    for (int i = 0; i < 10; i++) {
        stroke(true, false, 0); frames(10);
        stroke(false, true, 0); frames(10);
    }
    CHECK(p.mode == PIGEON_GROUND && p.y == 0 && p.heading == 0);
    stroke(true, true, TAKEOFF_PAIR_FRAMES + 4);
    CHECK(p.mode == PIGEON_GROUND);
}

static void test_peck(void)                                  /* F-14 */
{
    int count, grain;
    item_t *items;

    start();
    items = world_items(&count);
    CHECK(count_items(OBJECT_GRAIN, &grain) == 30);
    tap_b(6);
    CHECK(act.grains == 0 && act.peck > 0.5f);               /* nothing there */
    for (int i = 0; i < 5; i++) {
        CHECK(walk_to(items[grain + i].x, items[grain + i].z));
        tap_b(6);
        CHECK(act.grains == i + 1);
    }
    frames(GRAIN_BACK_FRAMES);
    for (int i = 0; i < 5; i++) CHECK(items[grain + i].back_in == 0);
    CHECK(walk_to(items[grain].x, items[grain].z));
    tap_b(PECK_FRAMES + 5);                                  /* too long */
    CHECK(act.grains == 5);
}

static void test_beak(void)                                  /* F-15 */
{
    int count, twig;
    item_t *items;

    start();
    items = world_items(&count);
    CHECK(count_items(OBJECT_TWIG, &twig) == 5);
    CHECK(walk_to(items[twig].x, items[twig].z));
    raw.held = BTN_B;
    frames(PECK_FRAMES - 2);
    CHECK(act.in_beak < 0);
    frames(5);
    CHECK(act.in_beak == twig && items[twig].holder == 0);
    raw.stick.y = 1;
    frames(120);
    raw.stick.y = 0;
    CHECK(hypotf(items[twig].x - p.x, items[twig].z - p.z) < 1);
    for (int i = 0; i < 5; i++) { stroke(true, true, 2); frames(15); }
    CHECK(act.in_beak == twig && items[twig].y > 2);         /* and flies */
    raw.held = 0;
    frames(120);
    CHECK(act.in_beak < 0 && items[twig].holder < 0 && items[twig].y == 0);
}

static void test_feet(void)                                  /* F-12 */
{
    int count, twig, caught = 0;
    item_t *items;

    for (int i = 0; i < 12; i++) {       /* passing at different heights */
        start();
        items = world_items(&count);
        count_items(OBJECT_TWIG, &twig);
        const float side = (i % 3 - 1) * 0.8f;
        glide_at(items[twig].x + side, 1.7f + i * 0.05f, items[twig].z + 5, 0);
        raw.held = BTN_Z;
        frames(50);
        if (act.in_feet != twig) continue;
        caught++;
        CHECK(p.mode != PIGEON_LAND);
        for (int k = 0; k < 4; k++) { stroke(true, true, 2); frames(15); }
        CHECK(act.in_feet == twig && items[twig].y > 2);
        raw.held = 0;
        frames(1);
        CHECK(act.in_feet < 0);
        frames(150);
        CHECK(items[twig].y == 0);
    }
    printf("grabbed %d of 12\n", caught);
    CHECK(caught == 12);
}

static void test_boxes(void)
{
    int count;
    const world_object_t *o = world_objects(&count);

    for (int i = 0; i < count; i++) {
        if (o[i].kind != OBJECT_BOX) continue;
        /* land on top, then walk over the edge */
        glide_at(o[i].x, o[i].height + 1.5f, o[i].z, 30);
        raw.held = BTN_Z;
        p.speed = 1;
        frames(200);
        CHECK(p.mode == PIGEON_GROUND && p.y == o[i].height);
        raw.held = 0;
        raw.stick.y = 1;
        int n = 0;
        while (p.mode == PIGEON_GROUND && n++ < 1200) frame();
        CHECK(p.mode == PIGEON_GLIDE && p.y > o[i].height - 0.5f);

        /* fly into the side from eight directions: never inside, and on */
        for (int dir = 0; dir < 8; dir++) {
            const float h = dir * 45.0f / DEGREES_PER_RADIAN;
            const float back = o[i].width + 8;
            glide_at(o[i].x + sinf(h) * back + 1, o[i].height - 0.5f,
                     o[i].z + cosf(h) * back, dir * 45.0f);
            p.speed = DIVE_SPEED;
            frames(150);
        }
        /* walk against the wall */
        start();
        p.x = o[i].x;
        p.z = o[i].z + o[i].width + 1;
        raw.stick.y = 1;
        frames(600);
    }
}

/* F-10 and the boxes: five minutes of random play. */
static void test_random(void)
{
    start();
    srand(7);
    int modes[5] = { 0 };
    for (int i = 0; i < 60 * 60 * 5; i++) {
        if (rand() % 40 == 0) raw.held ^= BTN_Z;
        if (rand() % 40 == 0) raw.held ^= BTN_B;
        if (rand() % 50 == 0) { raw.stick.x = rand() % 201 / 100.0f - 1;
                                raw.stick.y = rand() % 201 / 100.0f - 0.5f; }
        if (rand() % 90 == 0) wings.tilt_right = rand() % 100 - 40;
        if (rand() % 90 == 0) wings.tilt_left = rand() % 100 - 40;
        const bool up = (i / 600) % 2 == 0;
        wings.push_right = up && i % 40 < 10 ? 0.12f : 0;
        wings.push_left = up && i % 40 < 10 && rand() % 4 ? 0.12f : 0;
        frame();
        modes[p.mode]++;
        CHECK(isfinite(p.x + p.z + p.speed) && p.y <= WORLD_CEILING);
        CHECK(fabsf(p.x) <= WORLD_HALF_SIZE && fabsf(p.z) <= WORLD_HALF_SIZE);
    }
    printf("random play: ground %d, flap %d, glide %d, dive %d, land %d frames\n",
           modes[0], modes[1], modes[2], modes[3], modes[4]);
    for (int i = 0; i < 5; i++) CHECK(modes[i] > 0);
}

/* The acceptance of the phase, in one go. */
static void test_whole_round(void)
{
    int count, grain, twig;
    item_t *items;

    glide_at(0, 4, 12, 0);
    items = world_items(&count);
    count_items(OBJECT_GRAIN, &grain);
    count_items(OBJECT_TWIG, &twig);
    raw.held = BTN_Z;
    while (p.mode != PIGEON_GROUND) frame();
    raw.held = 0;
    frames(60);
    CHECK(walk_to(items[grain].x, items[grain].z));
    tap_b(6);
    CHECK(act.grains == 1);
    CHECK(walk_to(items[twig].x, items[twig].z));
    raw.held = BTN_B;
    frames(30);
    CHECK(act.in_beak == twig);
    for (int i = 0; i < 6; i++) { stroke(true, true, 1); frames(15); }
    CHECK(p.y > 3 && act.in_beak == twig);
}

int main(void)
{
    test_stick();
    test_landing();
    test_takeoff();
    test_peck();
    test_beak();
    test_feet();
    test_boxes();
    test_random();
    test_whole_round();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
