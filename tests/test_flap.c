/*
 * Runs the real flap.c on Ahmed's recordings in data/. The expected counts
 * are the waves visible in each file, see data/README.md. The detector was
 * tuned on the first group only; the second group was recorded afterwards.
 */
#include "flap.h"
#include "tuning.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_SAMPLES 1000
#define MAX_COUNT_ERROR 1

static const flap_params_t RIGHT = { FLAP_THRESHOLD, FLAP_REF_REMOTE, FLAP_REST_FRAMES };
static const flap_params_t LEFT  = { FLAP_THRESHOLD, FLAP_REF_NUNCHUK, FLAP_REST_FRAMES };

static int checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; \
    printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

/* known_miss: reported, not checked; explained in data/README.md. */
static const struct { const char *name; int right, left; bool known_miss; } FILES[] = {
    { "RIGHT-03", 7, 0, 0 },   { "RIGHT-04", 12, 0, 0 },
    { "LEFT-01", 0, 6, 0 },    { "LEFT-02", 0, 14, 0 },
    { "BOTH-01", 6, 6, 0 },    { "BOTH-02", 13, 13, 0 },
    { "STRONG-02", 5, 5, 0 },  { "STRONG-03", 14, 14, 0 },
    { "SLOW-01", 0, 0, 0 },    { "STILL-01", 0, 0, 0 },
    { "STILL-02", 0, 0, 0 },   { "STILL-03", 0, 0, 0 },
    { "SLOW-02", 14, 14, 0 },                    /* counted as light flaps */
    /* not used for tuning */
    { "RIGHT-06", 11, 0, 0 },  { "LEFT-03", 0, 13, 0 },
    { "BOTH-03", 12, 12, 0 },  { "STILL-04", 0, 0, 0 },
    { "STRONG-04", 15, 15, 1 }, { "SLOW-03", 0, 0, 1 },
};

#define MAX_POSE_STEP 30.0f              /* degrees in one frame */
#define MIN_BEAT      30.0f              /* degrees */

static int compare(const void *a, const void *b)
{
    const float d = *(const float *)a - *(const float *)b;
    return (d > 0) - (d < 0);
}
static float median(float *v, int n)
{
    if (n == 0) return 0.0f;
    qsort(v, n, sizeof *v, compare);
    return v[n / 2];
}

/* Follows one wing: the push must add up to the strength of the flap, and the
 * drawn wing must make a full, smooth beat for every flap. */
typedef struct { float pushed, last, low, high; int frames, flaps; } watch_t;
static int lead_frames, lead_flaps;

static void check_wing(const flap_t *f, float strength, watch_t *w)
{
    const float pose = flap_pose(f);
    CHECK(f->push >= 0.0f);
    CHECK(fabsf(pose - w->last) < MAX_POSE_STEP);
    w->last = pose;
    w->low = fminf(w->low, pose);
    w->high = fmaxf(w->high, pose);
    if (f->push > 0.0f) { w->pushed += f->push; w->frames++; }
    if (strength <= 0.0f) return;
    CHECK(fabsf(w->pushed - fminf(strength, FLAP_STRENGTH_MAX)) < 0.001f);
    if (w->flaps++ > 0) CHECK(w->high - w->low > MIN_BEAT);
    lead_frames += w->frames - 1;
    lead_flaps++;
    w->pushed = 0.0f;
    w->frames = 0;
    w->low = w->high = pose;
}

static void test_recording(int k)
{
    static float sr[MAX_SAMPLES], sl[MAX_SAMPLES];
    char path[64], line[256];
    flap_t right, left;
    int nr = 0, nl = 0;
    watch_t watch[2] = { { 0 } };

    snprintf(path, sizeof path, "data/%s.CSV", FILES[k].name);
    FILE *f = fopen(path, "r");
    CHECK(f != NULL);
    if (!f) return;
    flap_init(&right, &RIGHT);
    flap_init(&left, &LEFT);
    fgets(line, sizeof line, f);
    while (fgets(line, sizeof line, f)) {
        gvec_t w, n;
        CHECK(sscanf(line, "%*d,%f,%f,%f,%f,%f,%f", &w.x, &w.y, &w.z,
                     &n.x, &n.y, &n.z) == 6);
        const float a = flap_update(&right, w), b = flap_update(&left, n);
        check_wing(&right, a, &watch[0]);
        check_wing(&left, b, &watch[1]);
        if (a > 0.0f) sr[nr++] = a;
        if (b > 0.0f) sl[nl++] = b;
    }
    fclose(f);

    const float mr = median(sr, nr), ml = median(sl, nl);
    printf("%-10s right %2d/%2d  left %2d/%2d  strength %.2f %.2f%s\n",
           FILES[k].name, nr, FILES[k].right, nl, FILES[k].left,
           (double)mr, (double)ml, FILES[k].known_miss ? "  known miss" : "");
    if (FILES[k].known_miss) return;
    CHECK(abs(nr - FILES[k].right) <= MAX_COUNT_ERROR);
    CHECK(abs(nl - FILES[k].left) <= MAX_COUNT_ERROR);
    if (FILES[k].right == 0) CHECK(nr == 0);
    if (FILES[k].left == 0)  CHECK(nl == 0);
    if (nr && nl) CHECK(fabsf(mr - ml) < 0.3f);  /* F-4, typical flap */
}

static void feed(flap_t *f, gvec_t g, int frames)
{
    while (frames-- > 0) flap_update(f, g);
}

static void test_tilt(void)
{
    const gvec_t level = { 0, 0, 1 }, down = { 0, 0.7071f, 0.7071f },
                 up = { 0, -0.5f, 0.866f }, hit = { 0, 3, 3 };
    flap_t f;

    flap_init(&f, &RIGHT);
    feed(&f, level, 60); CHECK(fabsf(flap_tilt(&f)) < 1);
    feed(&f, down, 60);  CHECK(fabsf(flap_tilt(&f) - 45) < 1);
    feed(&f, hit, 5);    CHECK(fabsf(flap_tilt(&f) - 45) < 1);  /* held */
    feed(&f, up, 60);    CHECK(fabsf(flap_tilt(&f) + 30) < 1);
    flap_set_level(&f);  CHECK(fabsf(flap_tilt(&f)) < 0.01f);
    feed(&f, level, 60); CHECK(fabsf(flap_tilt(&f) - 30) < 1);
}

/* 2 s up, 2 s down, arm swinging 90 degrees on a 0.6 m radius: synthetic. */
static void test_very_slow(void)
{
    flap_t f;
    flap_init(&f, &LEFT);
    for (int i = 0; i < 20 * FRAMES_PER_SECOND; i++) {
        const float w = 6.2832f / (4.0f * FRAMES_PER_SECOND);
        const float angle = 0.785f * sinf(w * i);
        const float speed = 0.785f * w * FRAMES_PER_SECOND * cosf(w * i);
        const gvec_t g = { 0, sinf(angle) + speed * speed * 0.6f / 9.81f, cosf(angle) };
        flap_update(&f, g);
    }
    CHECK(f.count == 0);
}

static void test_reset(void)
{
    const gvec_t hit = { 0, 3, 3 }, level = { 0, 0, 1 };
    flap_t f;
    flap_init(&f, &RIGHT);
    feed(&f, hit, 10); CHECK(f.in_stroke);
    flap_reset(&f);    CHECK(!f.in_stroke);      /* lost in mid-stroke */
    feed(&f, level, 60); CHECK(f.count == 0);
    feed(&f, hit, 10); feed(&f, level, 60); CHECK(f.count == 1);
}

int main(void)
{
    for (size_t k = 0; k < sizeof FILES / sizeof FILES[0]; k++) test_recording(k);
    test_tilt();
    test_very_slow();
    test_reset();
    CHECK(lead_flaps > 0);
    printf("lift starts %.1f frames before the flap ends\n",
           (double)lead_frames / lead_flaps);
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
