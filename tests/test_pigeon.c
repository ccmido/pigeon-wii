/*
 * Flies the real flap.c and pigeon.c with Ahmed's recordings, then shakes the
 * flight with random input to check the limits of the world.
 */
#include "flap.h"
#include "pigeon.h"
#include "tuning.h"
#include "world.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks, failures;
static const orders_t NO_ORDERS = { 0 };
#define CHECK(c) do { checks++; if (!(c)) { failures++; \
    printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

typedef struct { float gained, turned, drift; bool dived, left_dive, flew; } flight_t;

static void airborne(pigeon_t *p, float y)
{
    pigeon_init(p);
    p->mode = PIGEON_GLIDE;
    p->y = y;
    p->speed = GLIDE_SPEED;
    p->since_flap = GLIDE_AFTER_FRAMES;
}

static flight_t fly(const char *name, float start_y)
{
    const flap_params_t pr = { FLAP_THRESHOLD, FLAP_REF_REMOTE, FLAP_REST_FRAMES };
    const flap_params_t pl = { FLAP_THRESHOLD, FLAP_REF_NUNCHUK, FLAP_REST_FRAMES };
    flight_t out = { 0 };
    flap_t right, left;
    pigeon_t p;
    char path[64], line[256];
    int frame = 0;

    flap_init(&right, &pr);
    flap_init(&left, &pl);
    if (start_y > 0) airborne(&p, start_y); else pigeon_init(&p);
    snprintf(path, sizeof path, "data/%s.CSV", name);
    FILE *f = fopen(path, "r");
    CHECK(f != NULL);
    if (!f) return out;
    fgets(line, sizeof line, f);
    while (fgets(line, sizeof line, f)) {
        gvec_t w, n;
        sscanf(line, "%*d,%f,%f,%f,%f,%f,%f", &w.x, &w.y, &w.z, &n.x, &n.y, &n.z);
        wings_t wings;
        wings.flap_right = flap_update(&right, w);
        wings.flap_left = flap_update(&left, n);
        wings.push_right = right.push;
        wings.push_left = left.push;
        if (++frame == 40) { flap_set_level(&right); flap_set_level(&left); }
        wings.tilt_right = frame < 40 ? 0 : flap_tilt(&right);
        wings.tilt_left = frame < 40 ? 0 : flap_tilt(&left);

        const float y = p.y, heading = p.heading;
        pigeon_update(&p, &wings, &NO_ORDERS);
        out.gained += p.y - y;
        out.turned += wrap_degrees(p.heading - heading);
        if (fabsf(out.turned) > out.drift) out.drift = fabsf(out.turned);
        if (p.mode == PIGEON_DIVE) out.dived = true;
        else if (out.dived && p.mode == PIGEON_GLIDE) out.left_dive = true;
        if (p.mode != PIGEON_GROUND) out.flew = true;
        if (start_y > 0 && p.y < 10) p.y = 10;       /* room for a long dive */
        p.x = p.z = 0;       /* the edge turns it home; tested separately */
    }
    fclose(f);
    printf("%-10s from %2.0f m: %+6.1f m, turned %+5.0f%s%s\n", name,
           (double)start_y, (double)out.gained, (double)out.turned,
           out.dived ? ", dived" : "", out.left_dive ? ", left the dive" : "");
    return out;
}

static void test_recordings(void)
{
    static const char *const both[] = { "BOTH-01", "BOTH-02", "BOTH-03",
                                        "STRONG-02", "STRONG-03" };
    static const char *const still[] = { "STILL-02", "STILL-03", "STILL-04" };
    flight_t f;

    for (int i = 0; i < 5; i++) {
        f = fly(both[i], 20); CHECK(f.gained > 5 && f.drift < 10 && !f.dived);
        f = fly(both[i], 0);  CHECK(f.flew && f.gained > 1);      /* take-off */
    }
    f = fly("RIGHT-03", 20); CHECK(f.turned > 60);                /* F-7 */
    f = fly("RIGHT-06", 20); CHECK(f.turned > 60);
    f = fly("LEFT-01", 20);  CHECK(f.turned < -60);
    f = fly("LEFT-03", 20);  CHECK(f.turned < -60);
    f = fly("SLOW-03", 20);  CHECK(f.gained < 0);
    f = fly("STILL-01", 40); CHECK(f.dived);
    for (int i = 0; i < 3; i++) {
        f = fly(still[i], 40); CHECK(f.dived && f.left_dive && f.drift < 10);
    }
    /* one wing alone never takes off (F-16) */
    f = fly("STILL-04", 0);  CHECK(!f.flew);
    f = fly("RIGHT-03", 0);  CHECK(!f.flew && f.turned == 0);
    f = fly("RIGHT-06", 0);  CHECK(!f.flew);
    f = fly("LEFT-01", 0);   CHECK(!f.flew);
    f = fly("LEFT-03", 0);   CHECK(!f.flew);
    f = fly("SLOW-02", 0);   CHECK(f.flew);
}

static void test_glide_and_bank(void)
{
    const wings_t level = { 0 }, lean_left = { 0, 0, 0, 0, -25, 25 },
                  lean_right = { 0, 0, 0, 0, 25, -25 }, slight = { 0, 0, 0, 0, -8, 8 };
    pigeon_t p;

    airborne(&p, 20);
    for (int i = 0; i < 180; i++) pigeon_update(&p, &level, &NO_ORDERS);      /* F-8, 3 s */
    CHECK(p.mode == PIGEON_GLIDE && p.y < 20 && p.y > 16.5f);
    CHECK(fabsf(p.speed - GLIDE_SPEED) < 0.1f && fabsf(p.heading) < 0.1f);
    for (int i = 0; i < 60; i++) pigeon_update(&p, &slight, &NO_ORDERS);
    CHECK(fabsf(p.heading) < 0.1f);
    for (int i = 0; i < 60; i++) pigeon_update(&p, &lean_left, &NO_ORDERS);
    CHECK(p.heading > 20 && p.x < 0 && p.bank > 5);
    airborne(&p, 20);
    for (int i = 0; i < 60; i++) pigeon_update(&p, &lean_right, &NO_ORDERS);
    CHECK(p.heading < -20 && p.x > 0 && p.bank < -5);
}

static void test_response(void)                                  /* N-3 */
{
    const wings_t flap = { 0, 0, 1, 0, 0, 0 };
    pigeon_t p;
    airborne(&p, 20);
    const float climb = p.climb;
    pigeon_update(&p, &flap, &NO_ORDERS);
    CHECK(p.climb > climb + 0.5f);
}

static float random_float(float lo, float hi)
{
    return lo + (hi - lo) * (float)rand() / (float)RAND_MAX;
}

static void test_limits(void)                                    /* F-10, N-4 */
{
    const wings_t hard = { 1.5f, 1.5f, 1.5f, 1.5f, 0, 0 }, none = { 0 };
    pigeon_t a, b, alone;
    float highest = 0;

    /* straight at each edge, fast: must come back */
    for (int dir = 0; dir < 8; dir++) {
        const wings_t dive = { 0, 0, 0, 0, 40, 40 };
        airborne(&a, 45);
        a.heading = wrap_degrees(dir * 45.0f);
        a.x = -sinf(a.heading / DEGREES_PER_RADIAN) * (WORLD_HALF_SIZE - 30);
        a.z = -cosf(a.heading / DEGREES_PER_RADIAN) * (WORLD_HALF_SIZE - 30);
        a.speed = DIVE_SPEED;
        for (int i = 0; i < 600; i++) {
            pigeon_update(&a, &dive, &NO_ORDERS);
            if (a.y < 5) a.y = 5;
            CHECK(fabsf(a.x) < WORLD_HALF_SIZE && fabsf(a.z) < WORLD_HALF_SIZE);
        }
    }

    pigeon_init(&a);                                             /* ceiling */
    for (int i = 0; i < 60 * 60; i++) {
        pigeon_update(&a, i % 20 ? &none : &hard, &NO_ORDERS);
        if (a.y > highest) highest = a.y;
    }
    CHECK(highest > 40 && highest <= WORLD_CEILING);

    srand(1);                            /* a dummy neighbour changes nothing */
    pigeon_init(&a); pigeon_init(&b); pigeon_init(&alone);
    for (int i = 0; i < 60 * 60 * 5; i++) {
        wings_t w = { 0 }, other = { 0 };
        if (rand() % 25 == 0) w.push_right = w.flap_right = random_float(0, 3);
        if (rand() % 25 == 0) w.push_left = w.flap_left = random_float(0, 3);
        if (rand() % 600 < 400) { w.tilt_right = random_float(-180, 180);
                                  w.tilt_left = random_float(-180, 180); }
        other.push_left = other.flap_left = rand() % 30 ? 0 : 1;
        pigeon_update(&a, &w, &NO_ORDERS);
        pigeon_update(&b, &other, &NO_ORDERS);
        pigeon_update(&alone, &w, &NO_ORDERS);
        CHECK(a.y >= 0 && a.y <= WORLD_CEILING);
        CHECK(!world_inside_box(a.x, a.y + 0.1f, a.z, 0.0f));
        CHECK(fabsf(a.x) <= WORLD_HALF_SIZE && fabsf(a.z) <= WORLD_HALF_SIZE);
        CHECK(isfinite(a.speed) && a.speed >= 0 && a.speed <= DIVE_SPEED);
    }
    CHECK(memcmp(&a, &alone, sizeof a) == 0);
}

int main(void)
{
    test_recordings();
    test_glide_and_bank();
    test_response();
    test_limits();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
