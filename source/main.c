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
#include "tuning.h"
#include "world.h"

#include <math.h>
#include <stdio.h>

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
    pigeon_init(&p->pigeon);
    ground_init(&p->actions);
    world_reset_items();
    camera_reset(&p->camera, &p->pigeon);
    render_fps_restart();
    flap_set_level(&p->right);
    flap_set_level(&p->left);
}

static void play(player_t *p)
{
    const orders_t orders = ground_orders(&p->actions, &p->pigeon, &p->in);

    pigeon_update(&p->pigeon, &p->wings, &orders);
    ground_update(&p->actions, &p->pigeon, &p->in, p->chan);
    camera_update(&p->camera, &p->pigeon, &p->actions.look);
    wing_pose_update(&p->pose, flap_pose(&p->right), flap_pose(&p->left),
                     &p->pigeon);
}

static void update_game(player_t *first, bool ready)
{
    const input_t *menu = &first->in;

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
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!players[i].active) continue;
        if (players[i].in.down & BTN_MINUS)
            restart(&players[i]);
        else if (game.state == GAME_PLAY)
            play(&players[i]);
    }
    if (game.state == GAME_PLAY) world_update_items();
}

static void draw_play(const player_t *p, bool ready)
{
    const region_t *r = &p->region;
    char text[UI_TEXT_SIZE];

    render_world(r, &p->camera);
    for (int i = 0; i < MAX_PLAYERS; i++)
        if (players[i].active)
            render_pigeon(&players[i].pigeon, &players[i].actions,
                          &players[i].pose);
    render_world_end();

    snprintf(text, sizeof text, "HEIGHT %.0f  SPEED %.0f  GRAINS %d",
             (double)p->pigeon.y, fabs((double)p->pigeon.speed),
             p->actions.grains);
    render_text(r, UI_MARGIN, UI_MARGIN, COL_TEXT, text);

    if (!ready) {
        const char *what = !p->in.remote_ok  ? "WII REMOTE NOT FOUND"
                         : !p->in.nunchuk_ok ? "NUNCHUK NOT FOUND"
                                             : "RECONNECTING";
        render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_PLAY_STATE * UI_LINE,
                    COL_WARN, "GAME STOPPED");
        render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_PLAY_LOST * UI_LINE,
                    COL_BAD, what);
    } else if (game.state == GAME_PAUSED) {
        render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_PLAY_STATE * UI_LINE,
                    COL_WARN, "PAUSED");
    }
    /* Nothing but height and speed while flying. */
    if (ready && game.state == GAME_PLAY && p->pigeon.mode != PIGEON_GROUND)
        return;
    render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_PLAY_TITLE * UI_LINE, COL_TEXT,
                "PIGEON-WII  PHASE 5");
    snprintf(text, sizeof text, "FPS %.0f  LOWEST %.0f", (double)render_fps(),
             (double)render_fps_lowest());
    render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_PLAY_FPS * UI_LINE, COL_TEXT,
                text);
    render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_HELP * UI_LINE, COL_TEXT,
                "HANDS LEVEL: - START   + PAUSE");
    render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_HELP2 * UI_LINE, COL_TEXT,
                "1 CALIBRATION   HOME EXIT");
}

int main(void)
{
    const region_t full = { 0, 0, SCREEN_W, SCREEN_H };

    render_init();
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

    render_exit();
    return 0;
}
