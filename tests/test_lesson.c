/*
 * The lesson and the learning of a player's strength, on Ahmed's real
 * recordings. Other players are imitated by weakening them, which is not the
 * same as a real weaker player. Also two players at once (N-4).
 */
#include "camera.h"
#include "ground.h"
#include "lesson.h"
#include "tuning.h"
#include "world.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; \
    printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

typedef struct {
    flap_t right, left;
    pigeon_t p;
    actions_t act;
    input_t in;
    input_raw_t raw;
    camera_t cam;
    lesson_t lesson;
    int chan;
} body_t;

static void start(body_t *b, int chan)
{
    const flap_params_t r = { FLAP_THRESHOLD, FLAP_REF_REMOTE, FLAP_REST_FRAMES };
    const flap_params_t l = { FLAP_THRESHOLD, FLAP_REF_NUNCHUK, FLAP_REST_FRAMES };
    memset(b, 0, sizeof *b);
    b->chan = chan;
    b->raw.remote_ok = b->raw.nunchuk_ok = true;
    flap_init(&b->right, &r);
    flap_init(&b->left, &l);
    pigeon_init(&b->p);
    ground_init(&b->act);
    camera_reset(&b->cam, &b->p);
}

static void frame(body_t *b, gvec_t r, gvec_t l)
{
    wings_t w = { 0 };
    b->raw.remote_g = r;
    b->raw.nunchuk_g = l;
    input_update(&b->in, &b->raw);
    w.flap_right = flap_update(&b->right, r);
    w.flap_left = flap_update(&b->left, l);
    w.push_right = b->right.push;
    w.push_left = b->left.push;
    w.tilt_right = flap_tilt(&b->right);
    w.tilt_left = flap_tilt(&b->left);
    CHECK(w.push_right >= 0 && w.push_left >= 0);
    const orders_t o = ground_orders(&b->act, &b->p, &b->in);
    pigeon_update(&b->p, &w, &o);
    ground_update(&b->act, &b->p, &b->in, b->chan);
    camera_update(&b->cam, &b->p, &b->act.look);
    lesson_update(&b->lesson, &b->p, &b->act, &b->right, &b->left);
}

static void still(body_t *b, int n)
{
    const gvec_t level = { 0, 0, 1 };
    while (n-- > 0) { frame(b, level, level); world_update_items(); }
}

static gvec_t weaken(gvec_t g, float k)
{
    const float m = sqrtf(g.x * g.x + g.y * g.y + g.z * g.z);
    const float q = m <= 1 ? 1 : (1 + (m - 1) * k) / m;
    const gvec_t out = { g.x * q, g.y * q, g.z * q };
    return out;
}

/* Returns the frames played; stops early when the lesson reaches a step. */
static int play(body_t *b, const char *name, float k, lesson_step_t until)
{
    char s[256];
    gvec_t r, l;
    int n = 0;
    snprintf(s, sizeof s, "data/%s.CSV", name);
    FILE *f = fopen(s, "r");
    CHECK(f != NULL);
    if (!f) return 0;
    CHECK(fgets(s, sizeof s, f) != NULL);
    while ((until == LESSON_OFF || b->lesson.step < until) &&
           fgets(s, sizeof s, f)) {
        if (sscanf(s, "%*d,%f,%f,%f,%f,%f,%f", &r.x, &r.y, &r.z, &l.x, &l.y,
                   &l.z) != 6) continue;
        frame(b, weaken(r, k), weaken(l, k));
        n++;
    }
    fclose(f);
    return n;
}

static void tap(body_t *b, uint32_t button, int n)
{
    b->raw.held |= button;
    still(b, n);
    b->raw.held &= ~button;
    still(b, 3);
}

static void learn(body_t *b, float k)
{
    start(b, 0);
    lesson_start(&b->lesson);
    still(b, LESSON_CALM_FRAMES + TILT_CALM_FRAMES + 2);
    CHECK(b->lesson.step == LESSON_FLAP);
    play(b, "BOTH-01", k, LESSON_FLY);
    CHECK(b->lesson.step >= LESSON_FLY);
}

/* Metres per second on three recordings the learning did not see. */
static float climb(const flap_params_t *r, const flap_params_t *l, float k)
{
    static const char *const FILES[] = { "BOTH-02", "BOTH-03", "STRONG-03" };
    float sum = 0;
    for (int i = 0; i < 3; i++) {
        body_t b;
        start(&b, 0);
        b.right.params = *r;
        b.left.params = *l;
        const int n = play(&b, FILES[i], k, LESSON_OFF);
        sum += b.p.y * FRAMES_PER_SECOND / n / 3;
    }
    return sum;
}

static void test_learning(void)
{
    static const float STRENGTH[] = { 1.3f, 1.0f, 0.85f, 0.7f, 0.55f, 0.4f };
    for (int i = 0; i < 6; i++) {
        const float k = STRENGTH[i];
        body_t b, usual;
        world_reset_items();
        start(&usual, 0);
        learn(&b, k);
        const float before = climb(&usual.right.params, &usual.left.params, k);
        const float after = climb(&b.right.params, &b.left.params, k);
        printf("player %3.0f%%: climb %.2f, after the lesson %.2f m/s\n",
               (double)k * 100, (double)before, (double)after);
        CHECK(after > 1.5f && after < 2.3f);

        /* hands at rest must still not flap */
        static const char *const REST[] = { "STILL-01", "STILL-02", "STILL-03",
                                            "STILL-04" };
        for (int f = 0; f < 4; f++) {
            body_t s;
            start(&s, 0);
            s.right.params = b.right.params;
            s.left.params = b.left.params;
            play(&s, REST[f], k, LESSON_OFF);
            CHECK(s.right.count == 0 && s.left.count == 0);
        }
    }
}

static void test_whole_lesson(float k)
{
    body_t b;
    int count;

    world_reset_items();
    learn(&b, k);
    for (int i = 0; i < 20 && b.lesson.step == LESSON_FLY; i++) {
        b.p.x = b.p.z = 0;
        play(&b, "BOTH-02", k, LESSON_GLIDE);
    }
    CHECK(b.lesson.step == LESSON_GLIDE && b.p.y >= LESSON_HEIGHT);
    still(&b, GLIDE_AFTER_FRAMES + LESSON_GLIDE_FRAMES + 60);
    CHECK(b.lesson.step == LESSON_LAND);
    b.p.x = b.p.z = 0;                   /* not over a box */
    b.p.y = 1.5f;
    tap(&b, BTN_Z, 200);
    CHECK(b.p.mode == PIGEON_GROUND && b.lesson.step == LESSON_PECK);

    for (int i = 0, eaten = 0; eaten < LESSON_GRAINS; i++) {
        const item_t *item = &world_items(&count)[i];
        if (i >= count) { CHECK(!"enough grains"); break; }
        if (item->kind != OBJECT_GRAIN) continue;
        CHECK(b.lesson.step == LESSON_PECK);
        b.p.heading = 0;
        b.p.x = item->x;
        b.p.z = item->z + BEAK_AHEAD;
        tap(&b, BTN_B, 5);
        eaten++;
        CHECK(b.act.grains == eaten);
    }
    CHECK(b.lesson.step == LESSON_DONE && !lesson_running(&b.lesson));
    int numbers[WORDS_NUMBERS] = { 0 };
    CHECK(lesson_words(&b.lesson, numbers) == WORDS_DONE);
    printf("lesson done in %d seconds\n", numbers[0]);
    CHECK(numbers[0] == b.lesson.total / FRAMES_PER_SECOND);
    still(&b, LESSON_DONE_FRAMES);
    CHECK(b.lesson.step == LESSON_OFF);
}

static void test_giving_up(void)
{
    body_t b;
    world_reset_items();
    start(&b, 0);
    still(&b, 200);                      /* never begins on its own */
    CHECK(b.lesson.step == LESSON_OFF);

    b.right.params.threshold = 2.5f;     /* edited by hand */
    lesson_start(&b.lesson);
    still(&b, 100);
    CHECK(b.lesson.step == LESSON_FLAP &&
          b.right.params.threshold == LEARN_THRESHOLD);
    lesson_stop(&b.lesson, &b.right, &b.left);
    CHECK(b.right.params.threshold == 2.5f &&
          b.left.params.threshold == FLAP_THRESHOLD);

    /* shaking hands are not level yet */
    lesson_start(&b.lesson);
    play(&b, "BOTH-01", 1.0f, LESSON_FLAP);
    CHECK(b.lesson.step == LESSON_LEVEL);

    /* something to say at every step, with as many numbers as it needs */
    for (int step = LESSON_OFF; step <= LESSON_DONE; step++) {
        int n[WORDS_NUMBERS] = { -1, -1 };
        b.lesson.step = (lesson_step_t)step;
        const words_t w = lesson_words(&b.lesson, n);
        CHECK((w == WORDS_COUNT) == (step == LESSON_OFF));
        if (w == WORDS_COUNT) continue;
        for (int i = 0; i < WORDS_NUMBERS; i++)
            CHECK((n[i] >= 0) == (i < WORDS_MESSAGES[w].numbers));
    }
}

/* N-4: a second player changes nothing for the first. */
static void test_two_players(void)
{
    body_t alone, one, two;
    const gvec_t level = { 0, 0, 1 }, hard = { 0, 0, 4 };

    for (int together = 0; together < 2; together++) {
        world_reset_items();
        start(&one, 0);
        start(&two, 1);
        lesson_start(&two.lesson);
        two.p.x = 30;
        for (int i = 0; i < 1800; i++) {
            const gvec_t a = i % 50 < 8 ? hard : level;
            const gvec_t c = i % 37 < 8 && i > 100 ? hard : level;
            frame(&one, a, a);
            if (together) frame(&two, c, level);
            world_update_items();
        }
        if (!together) alone = one;
    }
    CHECK(one.p.y > 5 && two.right.count > 10);
    CHECK(memcmp(&one.p, &alone.p, sizeof one.p) == 0);
    CHECK(memcmp(&one.right, &alone.right, sizeof one.right) == 0);
    CHECK(memcmp(&one.cam, &alone.cam, sizeof one.cam) == 0);
}

int main(void)
{
    test_learning();
    test_whole_lesson(1.0f);
    test_whole_lesson(0.5f);
    test_giving_up();
    test_two_players();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
