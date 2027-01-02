/*
 * Phase 1 on the PC. Runs the real main loop, input logic, recording and
 * calibration screen. Only WPAD and GRRLIB are replaced: a script plays the
 * controller and the "screen" is a text buffer. Input here is synthetic.
 */
#include "input.h"
#include "record.h"
#include "render.h"
#include "sound.h"
#include "tuning.h"

#include <stdio.h>
#include <string.h>

int game_main(void);

static int checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; \
    printf("FAIL line %d (frame %d): %s\n", __LINE__, now, #c); } } while (0)

static int         now;                  /* scripted frame number */
static input_raw_t pad;
static char        screen[4096], shown[4096];
static uint32_t    display_frame = 1000;

static bool sees(const char *s) { return strstr(shown, s) != NULL; }
/* since_flap counts every frame the pigeon lives, and nobody flaps here. */
static pigeon_t drawn;
static long played(void) { return drawn.since_flap; }

/* fake render */
void render_init(void) {}
void render_exit(void) {}
void render_text(const region_t *r, int x, int y, uint32_t c, const char *t)
{
    (void)c;
    CHECK(x >= 0 && x + (int)strlen(t) * FONT_W <= r->w);   /* fits on screen */
    CHECK(y >= 0 && y + FONT_H <= r->h);
    strcat(screen, t); strcat(screen, "\n");
}
static const char *const NAMES[] = {
#define NAME(n) "<" #n ">",
    WORDS_LIST(NAME)
};
static void says(words_t what, const int *numbers)
{
    CHECK(what >= 0 && what < WORDS_COUNT);
    strcat(screen, NAMES[what]);
    for (int i = 0; i < WORDS_MESSAGES[what].numbers; i++) {
        CHECK(numbers != NULL && numbers[i] >= 0 && numbers[i] < 1000);
        sprintf(screen + strlen(screen), " %d", numbers[i]);
    }
    strcat(screen, "\n");
}
void render_say(const region_t *r, const pigeon_t *who, words_t what,
                const int *numbers)
{
    (void)r; (void)who;
    says(what, numbers);
}
void render_box(const region_t *r, int x, int y, int w, words_t what,
                const int *numbers)
{
    CHECK(x - w / 2 >= 0 && x + w / 2 <= r->w && y > 0 && y < r->h);
    says(what, numbers);
}
void render_line(const region_t *r, float x0, float y0, float x1, float y1,
                 uint32_t c)
{
    (void)c;
    CHECK(x0 >= 0 && x1 >= 0 && x0 <= r->w && x1 <= r->w);
    CHECK(y0 >= 0 && y1 >= 0 && y0 <= r->h && y1 <= r->h);
}
void render_world(const region_t *r, const camera_t *c) { (void)r; (void)c; }
void render_pigeon(const pigeon_t *p, const actions_t *a, const wing_pose_t *w)
{
    (void)a; (void)w;
    drawn = *p;
}
void render_world_end(void) {}
void wing_pose_update(wing_pose_t *w, float right, float left,
                      const pigeon_t *p)
{
    (void)w; (void)right; (void)left; (void)p;
}
void render_background(uint32_t rgba) { (void)rgba; }
void render_end_frame(void)
{
    strcpy(shown, screen); screen[0] = 0;
    display_frame += now == 1000 ? 2 : 1;                   /* one lost frame */
}
uint32_t render_frame(void) { return display_frame; }
float render_fps(void) { return 60.0f; }
float render_fps_lowest(void) { return 60.0f; }
void render_fps_restart(void) {}

/* fake sound */
static bool  sound_on = true;
static int   played_sounds[SOUND_COUNT];
static float wind;
void sound_init(void) {}
void sound_exit(void) {}
void sound_play(sound_t s, float v) { CHECK(v > 0 && v <= 1); played_sounds[s]++; }
void sound_flap(int player, bool right, float strength, bool begins)
{
    (void)right; (void)begins;
    CHECK(player == 0 && strength >= 0 && strength <= FLAP_STRENGTH_MAX);
    played_sounds[SOUND_FLAP]++;
}
void sound_wind(float v) { CHECK(v >= 0); wind = v; }
void sound_toggle(void) { sound_on = !sound_on; }
bool sound_is_on(void) { return sound_on; }

/* fake controller */
void input_init(void) {}
void input_read(int chan, input_t *in) { CHECK(chan == 0); input_update(in, &pad); }

static long frozen;
static void press(int at, uint32_t b) { if (now == at) pad.held |= b;
                                        if (now == at + 3) pad.held &= ~b; }

void input_scan(void)
{
    now++;
    pad.remote_g.z = 1.0f; pad.nunchuk_g.z = 1.0f;
    pad.remote_g.x = (now % 100) * 0.01f;

    /* connecting with 1+2 must not open the calibration screen */
    if (now == 5) { pad.remote_ok = true; pad.held = BTN_1 | BTN_2; }
    if (now == 15) pad.held = 0;
    if (now == 4) CHECK(sees("<NO_REMOTE>") && played() == 0);
    if (now == 10) CHECK(sees("<NO_NUNCHUK>") && !sees("CALIBRATION\n"));
    if (now == 20) pad.nunchuk_ok = true;
    if (now == 40) CHECK(sees("<WAIT>") && played() == 0);
    if (now == 60) CHECK(played() > 0 && !sees("<WAIT>") && sees("<HELP>"));

    /* F-2: losing the Nunchuk stops the game at once, then it resumes */
    if (now == 100) { frozen = played(); pad.nunchuk_ok = false; }
    if (now == 101) CHECK(sees("<NO_NUNCHUK>") && played() == frozen);
    if (now == 150) { CHECK(played() == frozen); pad.nunchuk_ok = true; }
    /* the screen now shows the frame before: 29 good frames, then 30 */
    if (now == 150 + INPUT_READY_FRAMES - 1) CHECK(played() == frozen);
    if (now == 150 + INPUT_READY_FRAMES) CHECK(played() == frozen + 1);
    if (now == 190) CHECK(played() > frozen);

    /* F-22: pause, pause survives a disconnection, reset */
    press(200, BTN_PLUS);
    if (now == 205) { CHECK(sees("<PAUSED>") && sees("LOWEST 60")); frozen = played(); }
    if (now == 210) pad.remote_ok = false;
    if (now == 211) CHECK(sees("<NO_REMOTE>"));
    if (now == 220) pad.remote_ok = true;
    if (now == 270) CHECK(sees("<PAUSED>") && played() == frozen);
    press(280, BTN_PLUS);
    if (now == 290) CHECK(!sees("<PAUSED>") && played() > frozen);
    press(300, BTN_MINUS);
    if (now == 303) CHECK(played() < 5);

    /* F-20 and recording */
    press(310, BTN_1);
    if (now == 312) CHECK(sees("CALIBRATION\n") && sees("SD OK") && sees("FPS 60") && sees("GROUND") && sees("STICK"));
    press(315, BTN_B | BTN_Z);
    if (now == 317) CHECK(sees("BUTTONS: B Z"));
    press(320, BTN_LEFT); press(325, BTN_LEFT);             /* wraps around */
    if (now == 330) CHECK(sees("- REC KIND         SLOW (5/6)"));
    press(335, BTN_RIGHT); press(340, BTN_RIGHT);
    if (now == 345) CHECK(sees("- REC KIND         RIGHT (1/6)"));

    press(400, BTN_A);                                      /* full recording */
    if (now == 410) CHECK(sees("GET READY 3"));
    if (now == 590) CHECK(sees("RECORDING 15"));
    if (now == 700) pad.held |= BTN_HOME << 20;             /* unknown bit: no effect */
    if (now == 701) pad.held = 0;
    if (now == 1490) CHECK(sees("SAVED RIGHT-01.CSV"));

    press(1500, BTN_A);                                     /* stopped early */
    press(1750, BTN_A);
    if (now == 1760) CHECK(sees("SAVED RIGHT-02.CSV"));

    press(1800, BTN_A);                                     /* Nunchuk lost */
    if (now == 2000) pad.nunchuk_ok = false;
    if (now == 2002) CHECK(sees("CANCELLED") && sees("NOT FOUND"));
    press(2010, BTN_A);                                     /* refused */
    if (now == 2015) CHECK(!sees("GET READY"));
    if (now == 2020) pad.nunchuk_ok = true;

    press(2100, BTN_A);                                     /* left with 1 */
    press(2300, BTN_1);
    if (now == 2302) CHECK(sees("<HEIGHT> 0") && sees("<HELP>"));
    press(2310, BTN_1);
    if (now == 2312) CHECK(sees("CANCELLED"));

    /* F-21: edit a threshold while running, then back to the defaults */
    press(2320, BTN_DOWN);
    press(2330, BTN_RIGHT); press(2335, BTN_RIGHT);
    if (now == 2340) CHECK(sees("- THRESHOLD RIGHT  1.20") && sees("  THRESHOLD LEFT   1.00"));
    if (now == 2345) pad.held |= BTN_RIGHT;                 /* held: runs up */
    if (now == 2700) { CHECK(sees("- THRESHOLD RIGHT  8.00")); pad.held = 0; }
    press(2710, BTN_MINUS);
    if (now == 2715) CHECK(sees("- THRESHOLD RIGHT  1.00"));
    press(2720, BTN_UP); press(2725, BTN_UP); press(2730, BTN_LEFT);
    if (now == 2735) CHECK(sees("- REST             17"));

    /* phase 6: the sound button, the coo and the lesson */
    press(2800, BTN_1);
    if (now == 2803) CHECK(sees("<HELP>") && sound_on);
    press(2805, BTN_A);
    if (now == 2808) CHECK(sees("<HELP_MUTE>") && !sound_on);
    press(2810, BTN_B);
    if (now == 2815) CHECK(played_sounds[SOUND_PECK] == 1 && wind == 0);
    if (now == 2820) memset(played_sounds, 0, sizeof played_sounds);
    if (now == 3900) CHECK(played_sounds[SOUND_COO] == 2);
    press(3900, BTN_2);
    if (now == 3903) CHECK(sees("<LEVEL>"));
    press(3910, BTN_2);
    if (now == 3913) CHECK(!sees("<LEVEL>"));

    press(4000, BTN_HOME);
    if (now > 4002) { printf("FAIL: HOME did not exit\n"); failures++; pad.held = 0; }
}

static void test_format(void)
{
    char line[REC_LINE_SIZE];
    const rec_sample_t s = { 7, { 0.0124f, -0.034f, 1.003f },
                             { -2.5f, 0.0f, 0.987f }, BTN_B | BTN_Z };
    record_format_line(line, sizeof line, &s);
    CHECK(strcmp(line, "7,0.012,-0.034,1.003,-2.500,0.000,0.987,2050\n") == 0);
}

static int count_lines(const char *path, long *last_frame)
{
    char line[256];
    int n = 0;
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    while (fgets(line, sizeof line, f)) { n++; sscanf(line, "%ld,", last_frame); }
    fclose(f);
    return n;
}

int main(void)
{
    long last = -1;

    test_format();
    game_main();
    CHECK(count_lines("out/pigeon/RIGHT-01.CSV", &last) == REC_MAX_FRAMES + 1);
    CHECK(last == REC_MAX_FRAMES);       /* 899 + the one lost frame */
    last = -1;
    CHECK(count_lines("out/pigeon/RIGHT-02.CSV", &last) > 2);
    CHECK(count_lines("out/pigeon/RIGHT-03.CSV", &last) == -1);

    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
