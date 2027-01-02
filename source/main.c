/*
 * pigeon-wii - main loop and game states.
 *
 * Losing a controller is not a state: it is a condition on top of the states
 * (input_t.ready), so the game always returns to the state it was in. F-2.
 */
#include "debug.h"
#include "ground.h"
#include "input.h"
#include "player.h"
#include "record.h"
#include "render.h"
#include "sound.h"
#include "tuning.h"
#include "world.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

typedef enum { GAME_PLAY, GAME_PAUSED, GAME_CALIBRATION } game_state_t;

typedef struct {
    game_state_t state;
    game_state_t back_to;                /* where button 1 returns */
} game_t;

static player_t players[MAX_PLAYERS];
static game_t   game;

static bool all_ready(void)
{
    for (int i = 0; i < MAX_PLAYERS; i++)
        if (players[i].active && !players[i].in.ready) return false;
    return true;
}

static float update_wing(flap_t *wing, bool ok, gvec_t g)
{
    if (ok) return flap_update(wing, g);
    flap_reset(wing);
    return 0.0f;
}

static void update_player(player_t *p)
{
    input_read(p->chan, &p->in);
    p->wings.flap_right = update_wing(&p->right, p->in.remote_ok,
                                      p->in.remote_g);
    p->wings.flap_left = update_wing(&p->left, p->in.nunchuk_ok,
                                     p->in.nunchuk_g);
    p->wings.push_right = p->right.push;
    p->wings.push_left = p->left.push;
    p->wings.tilt_right = flap_tilt(&p->right);
    p->wings.tilt_left = flap_tilt(&p->left);
}

/* Back to the start; however the hands are held now becomes level. */
static void restart(player_t *p)
{
    int playing = 0;

    for (int i = 0; i < MAX_PLAYERS; i++)
        if (players[i].active) playing++;
    ground_drop(&p->actions);
    if (playing == 1) world_reset_items();   /* not under another player */
    pigeon_init(&p->pigeon);
    ground_init(&p->actions);
    memset(&p->heard, 0, sizeof p->heard);
    camera_reset(&p->camera, &p->pigeon);
    render_fps_restart();
    flap_set_level(&p->right);
    flap_set_level(&p->left);
}

static void hear_wing(const player_t *p, const flap_t *wing, bool right,
                      bool *stroke)
{
    if (wing->in_stroke) sound_flap(p->chan, right, wing->pushed, !*stroke);
    *stroke = wing->in_stroke;
}

/* Turns what happened in this frame into sounds. Returns the wind. */
static float hear(player_t *p)
{
    const pigeon_t *bird = &p->pigeon;
    const actions_t *a = &p->actions;
    heard_t *h = &p->heard;
    const bool in_air = bird->mode != PIGEON_GROUND;
    const float rush = in_air ? fabsf(bird->speed) / DIVE_SPEED : 0.0f;

    hear_wing(p, &p->right, true, &h->stroke_right);
    hear_wing(p, &p->left, false, &h->stroke_left);

    if (h->in_air && !in_air) sound_play(SOUND_LAND, VOLUME_LAND);
    h->in_air = in_air;
    if (a->b_frames == 1 && a->b_on_ground) sound_play(SOUND_PECK, VOLUME_PECK);
    if (a->grains > h->grains) sound_play(SOUND_EAT, VOLUME_EAT);
    h->grains = a->grains;

    if (in_air || fabsf(bird->speed) > COO_SPEED || h->stroke_right ||
        h->stroke_left || a->b_frames > 0)
        h->quiet_frames = 0;
    else if (++h->quiet_frames == COO_AFTER_FRAMES) {
        sound_play(SOUND_COO, VOLUME_COO);
        h->quiet_frames = COO_AFTER_FRAMES - COO_EVERY_FRAMES;
    }
    return VOLUME_WIND * rush * rush;
}

static void play(player_t *p)
{
    const orders_t orders = ground_orders(&p->actions, &p->pigeon, &p->in);

    pigeon_update(&p->pigeon, &p->wings, &orders);
    ground_update(&p->actions, &p->pigeon, &p->in, p->chan);
    camera_update(&p->camera, &p->pigeon, &p->actions.look);
    wing_pose_update(&p->pose, flap_pose(&p->right), flap_pose(&p->left),
                     &p->pigeon);
    lesson_update(&p->lesson, &p->pigeon, &p->actions, &p->right, &p->left);
}

static void toggle_lesson(player_t *p)
{
    if (lesson_running(&p->lesson)) {
        lesson_stop(&p->lesson, &p->right, &p->left);
    } else {
        restart(p);
        lesson_start(&p->lesson);
    }
}

static void update_game(player_t *first, bool ready)
{
    const input_t *menu = &first->in;
    float wind = 0.0f;

    sound_wind(0.0f);                    /* unless somebody flies below */

    if (menu->down & BTN_1) {
        if (game.state == GAME_CALIBRATION) {
            debug_leave();
            game.state = game.back_to;
        } else {
            game.back_to = game.state;
            game.state = GAME_CALIBRATION;
        }
        return;
    }
    if (game.state == GAME_CALIBRATION) {
        debug_update(first, render_frame());
        return;
    }
    if (!ready) return;

    if (menu->down & BTN_PLUS)
        game.state = game.state == GAME_PLAY ? GAME_PAUSED : GAME_PLAY;
    if (menu->down & BTN_A) sound_toggle();
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!players[i].active) continue;
        if (players[i].in.down & BTN_MINUS)
            restart(&players[i]);
        else if (game.state == GAME_PLAY) {
            if (players[i].in.down & BTN_2) toggle_lesson(&players[i]);
            play(&players[i]);
            wind = fmaxf(wind, hear(&players[i]));
        }
    }
    if (game.state == GAME_PLAY) world_update_items();
    sound_wind(wind);
}

/* What the pigeon says in its bubble. WORDS_COUNT: nothing. */
static words_t says(const player_t *p, bool ready, int numbers[WORDS_NUMBERS])
{
    if (!ready)
        return !p->in.remote_ok  ? WORDS_NO_REMOTE
             : !p->in.nunchuk_ok ? WORDS_NO_NUNCHUK : WORDS_WAIT;
    if (game.state == GAME_PAUSED) return WORDS_PAUSED;
    return lesson_words(&p->lesson, numbers);
}

static void draw_play(const player_t *p, bool ready)
{
    const region_t *r = &p->region;
    const int height = (int)lroundf(fmaxf(p->pigeon.y, 0.0f));
    const int speed = (int)lroundf(fabsf(p->pigeon.speed));
    const bool flying = ready && game.state == GAME_PLAY &&
                        p->pigeon.mode != PIGEON_GROUND;
    int numbers[WORDS_NUMBERS] = { 0 };
    char text[UI_TEXT_SIZE];

    render_world(r, &p->camera);
    for (int i = 0; i < MAX_PLAYERS; i++)
        if (players[i].active)
            render_pigeon(&players[i].pigeon, &players[i].actions,
                          &players[i].pose);
    render_world_end();

    /* from right to left */
    render_box(r, SCREEN_W / 2 + UI_TOP_STEP, UI_TOP_Y, UI_TOP_W, WORDS_HEIGHT,
               &height);
    render_box(r, SCREEN_W / 2, UI_TOP_Y, UI_TOP_W, WORDS_SPEED, &speed);
    render_box(r, SCREEN_W / 2 - UI_TOP_STEP, UI_TOP_Y, UI_TOP_W, WORDS_GRAINS,
               &p->actions.grains);

    const words_t bubble = says(p, ready, numbers);
    if (bubble != WORDS_COUNT) render_say(r, &p->pigeon, bubble, numbers);
    else if (!flying)
        render_box(r, SCREEN_W / 2, UI_HELP_Y, 0,
                   sound_is_on() ? WORDS_HELP : WORDS_HELP_MUTE, NULL);

    if (flying) return;
    snprintf(text, sizeof text, "PHASE 6  FPS %.0f  LOWEST %.0f",
             (double)render_fps(), (double)render_fps_lowest());
    render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_PLAY_FPS * UI_LINE, COL_TEXT,
                text);
}

int main(void)
{
    const region_t full = { 0, 0, SCREEN_W, SCREEN_H };

    render_init();
    sound_init();
    input_init();
    record_init();

    for (int i = 0; i < MAX_PLAYERS; i++) {
        players[i].chan = i;
        players[i].region = full;
        debug_defaults(&players[i]);
        pigeon_init(&players[i].pigeon);
        ground_init(&players[i].actions);
        camera_reset(&players[i].camera, &players[i].pigeon);
    }
    world_reset_items();
    players[0].active = true;            /* one player for now */

    for (;;) {
        input_scan();
        for (int i = 0; i < MAX_PLAYERS; i++)
            if (players[i].active) update_player(&players[i]);

        if (players[0].in.down & BTN_HOME) break;

        const bool ready = all_ready();
        update_game(&players[0], ready);

        const bool calibration = game.state == GAME_CALIBRATION;
        render_background(calibration ? COL_MENU : COL_SKY);
        if (calibration)
            debug_draw(&players[0]);
        else
            draw_play(&players[0], ready);
        render_end_frame();
    }

    sound_exit();
    render_exit();
    return 0;
}
