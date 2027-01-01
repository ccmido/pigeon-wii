/*
 * The camera (F-17) on flights made from Ahmed's recordings, and the objects
 * of the world (F-18).
 */
#include "camera.h"
#include "flap.h"
#include "tuning.h"
#include "world.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const stick_t middle = { 0 };
static const orders_t orders = { 0 };
static int checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; \
    printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

#define START_HEIGHT 60.0f               /* room for a long dive */

typedef struct { float shake, turn_shake, off_centre, distance; } watch_t;

static watch_t watch(const char *name)
{
    const flap_params_t pr = { FLAP_THRESHOLD, FLAP_REF_REMOTE, FLAP_REST_FRAMES };
    const flap_params_t pl = { FLAP_THRESHOLD, FLAP_REF_NUNCHUK, FLAP_REST_FRAMES };
    watch_t out = { 0 };
    flap_t right, left;
    pigeon_t p;
    camera_t c;
    char path[64], line[256];
    float last_y = 0, last_rise = 0, last_turn = 0;
    int frame = 0;

    flap_init(&right, &pr);
    flap_init(&left, &pl);
    pigeon_init(&p);
    p.mode = PIGEON_GLIDE;
    p.y = START_HEIGHT - 20;
    p.speed = GLIDE_SPEED;
    p.since_flap = GLIDE_AFTER_FRAMES;
    camera_reset(&c, &p);

    snprintf(path, sizeof path, "data/%s.CSV", name);
    FILE *f = fopen(path, "r");
    CHECK(f != NULL);
    if (!f) return out;
    fgets(line, sizeof line, f);
    while (fgets(line, sizeof line, f)) {
        gvec_t w, n;
        wings_t wings;
        float x, y, z;

        sscanf(line, "%*d,%f,%f,%f,%f,%f,%f", &w.x, &w.y, &w.z, &n.x, &n.y, &n.z);
        wings.flap_right = flap_update(&right, w);
        wings.flap_left = flap_update(&left, n);
        wings.push_right = right.push;
        wings.push_left = left.push;
        if (++frame == 40) { flap_set_level(&right); flap_set_level(&left); }
        wings.tilt_right = frame < 40 ? 0 : flap_tilt(&right);
        wings.tilt_left = frame < 40 ? 0 : flap_tilt(&left);
        pigeon_update(&p, &wings, &orders);

        const float heading = c.heading;
        camera_update(&c, &p, &middle);
        camera_eye(&c, &x, &y, &z);
        CHECK(y > 1.0f);

        /* where the pigeon is, as seen by the camera */
        const float h = c.heading / DEGREES_PER_RADIAN;
        const float dx = p.x - x, dy = p.y - y, dz = p.z - z;
        const float ahead = -dx * sinf(h) - dz * cosf(h);
        const float aside = dx * cosf(h) - dz * sinf(h);
        const float down = atan2f(VIEW_HEIGHT, VIEW_DISTANCE);
        const float off = fmaxf(fabsf(atan2f(dy, ahead) + down),
                                fabsf(atan2f(aside, ahead))) * DEGREES_PER_RADIAN;
        const float rise = (y - last_y) * FRAMES_PER_SECOND;
        const float turn = wrap_degrees(c.heading - heading) * FRAMES_PER_SECOND;
        if (frame > 45 && p.mode != PIGEON_GROUND) {
            out.shake = fmaxf(out.shake, fabsf(rise - last_rise) * FRAMES_PER_SECOND);
            out.turn_shake = fmaxf(out.turn_shake,
                                   fabsf(turn - last_turn) * FRAMES_PER_SECOND);
            out.off_centre = fmaxf(out.off_centre, off);
            out.distance = fmaxf(out.distance, sqrtf(dx * dx + dy * dy + dz * dz));
        }
        last_y = y;
        last_rise = rise;
        last_turn = turn;
    }
    fclose(f);
    printf("%-10s shake %4.1f m/s2, turning %3.0f deg/s2, off centre %4.1f deg, "
           "distance %.1f m\n", name, (double)out.shake, (double)out.turn_shake,
           (double)out.off_centre, (double)out.distance);
    return out;
}

static void test_flights(void)
{
    static const char *const names[] = { "BOTH-01", "BOTH-02", "BOTH-03",
        "STRONG-02", "STRONG-03", "RIGHT-03", "RIGHT-06", "LEFT-01", "LEFT-03",
        "SLOW-03", "STILL-02", "STILL-03", "STILL-04" };

    for (size_t i = 0; i < sizeof names / sizeof names[0]; i++) {
        const watch_t w = watch(names[i]);
        /* going into a dive is one big smooth move, not a shake */
        CHECK(w.shake < (strncmp(names[i], "STILL", 5) ? 5.5f : 8.0f));
        CHECK(w.turn_shake < 260.0f);
        CHECK(w.off_centre < 12.0f);     /* half the screen is 25 */
        CHECK(w.distance < 9.0f);
    }
}

static void test_reset(void)
{
    pigeon_t p;
    camera_t c = { .x = 50, .y = 30, .z = -20, .heading = 170, .around = 90 };
    float x, y, z;

    pigeon_init(&p);
    camera_reset(&c, &p);
    camera_eye(&c, &x, &y, &z);
    CHECK(fabsf(x) < 0.001f && fabsf(y - VIEW_HEIGHT) < 0.001f &&
          fabsf(z - VIEW_DISTANCE) < 0.001f);

    c.heading = 170;                     /* the short way round */
    p.heading = -170;
    camera_update(&c, &p, &middle);
    CHECK(c.heading > 170 || c.heading < -170);
}

static void test_look(void)
{
    const stick_t right = { 1, 0 }, up = { 0, 1 }, down = { 0, -1 };
    pigeon_t p;
    camera_t c;
    float x, y, z;

    pigeon_init(&p);
    p.y = p.floor = 20;
    camera_reset(&c, &p);
    for (int i = 0; i < 120; i++) camera_update(&c, &p, &right);
    camera_eye(&c, &x, &y, &z);
    CHECK(z < -4 && fabsf(c.around - LOOK_AROUND_MAX) < 1);  /* in front */
    float last = c.around;
    for (int i = 0; i < 90; i++) {                           /* let go */
        camera_update(&c, &p, &middle);
        CHECK(c.around <= last && last - c.around < 10);     /* no jump */
        last = c.around;
    }
    CHECK(c.around < 2);
    for (int i = 0; i < 120; i++) camera_update(&c, &p, &up);
    camera_eye(&c, &x, &y, &z);
    CHECK(y > 25);
    for (int i = 0; i < 240; i++) camera_update(&c, &p, &down);
    camera_eye(&c, &x, &y, &z);
    CHECK(y > 20 && y < 21);
}

/* Walks around every box, close to its walls: the camera stays outside. */
static void test_camera_and_boxes(void)
{
    int count;
    const world_object_t *o = world_objects(&count);
    float closest_eye = 99;

    for (int i = 0; i < count; i++) {
        if (o[i].kind != OBJECT_BOX) continue;
        pigeon_t p;
        camera_t c;
        pigeon_init(&p);
        for (int a = 0; a < 720; a++) {
            const float t = a * 0.5f / DEGREES_PER_RADIAN;
            float x, y, z;
            p.x = o[i].x + sinf(t) * (o[i].width * 0.7072f + 1);
            p.z = o[i].z + cosf(t) * (o[i].width * 0.7072f + 1);
            p.heading = wrap_degrees(a * 0.5f + 180 * (a / 360));
            if (a == 0) camera_reset(&c, &p);
            camera_update(&c, &p, &middle);
            camera_eye(&c, &x, &y, &z);
            CHECK(!world_inside_box(x, y, z, 0.1f));
            closest_eye = fminf(closest_eye, hypotf(x - p.x, z - p.z));
        }
    }
    CHECK(closest_eye < 5);              /* it did come closer at times */
}

static void test_objects(void)
{
    int count, kinds[3] = { 0 };
    const world_object_t *o = world_objects(&count);

    for (int i = 0; i < count; i++) {
        const float half = o[i].width * 0.7072f;     /* to a corner */
        const float limit = WORLD_HALF_SIZE - WORLD_EDGE - half;
        kinds[o[i].kind]++;
        CHECK(o[i].height > 0 && o[i].height < WORLD_CEILING);
        CHECK(fabsf(o[i].x) < limit && fabsf(o[i].z) < limit);
        if (o[i].kind == OBJECT_BOX)
            CHECK(hypotf(o[i].x, o[i].z) - half > START_CLEAR_RADIUS);
        for (int k = 0; k < count; k++)  /* nothing stands inside a box */
            if (k != i && o[k].kind == OBJECT_BOX)
                CHECK(hypotf(o[i].x - o[k].x, o[i].z - o[k].z)
                      > half + o[k].width * 0.7072f);
    }
    printf("%d boxes, %d grains, %d twig\n", kinds[0], kinds[1], kinds[2]);
    CHECK(kinds[OBJECT_BOX] == 24 && kinds[OBJECT_GRAIN] == 30 &&
          kinds[OBJECT_TWIG] == 5);
}

int main(void)
{
    test_flights();
    test_reset();
    test_look();
    test_camera_and_boxes();
    test_objects();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
