/*
 * pigeon-wii - main loop and game states.
 *
 * Losing a controller is not a state: it is a condition on top of the states
 * (input_t.ready), so the game always returns to the state it was in. F-2.
 */
#include "debug.h"
#include "input.h"
#include "player.h"
#include "record.h"
#include "render.h"
#include "tuning.h"

#include <stdio.h>

typedef enum { GAME_PLAY, GAME_PAUSED, GAME_CALIBRATION } game_state_t;

typedef struct {
    game_state_t state;
    game_state_t back_to;                /* where button 1 returns */
    uint32_t     play_frames;            /* stands in for the flight */
} game_t;

static player_t players[MAX_PLAYERS];
static game_t   game;

static bool all_ready(void)
{
    for (int i = 0; i < MAX_PLAYERS; i++)
        if (players[i].active && !players[i].in.ready) return false;
    return true;
}

static void update_wing(flap_t *wing, bool ok, gvec_t g)
{
    if (ok) flap_update(wing, g);
    else    flap_reset(wing);
}

static void update_player(player_t *p)
{
    input_read(p->chan, &p->in);
    update_wing(&p->right, p->in.remote_ok, p->in.remote_g);
    update_wing(&p->left, p->in.nunchuk_ok, p->in.nunchuk_g);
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
    if (game.state == GAME_PLAY)
        game.play_frames++;
    if (menu->down & BTN_MINUS)
        game.play_frames = 0;
}

static void draw_play(const player_t *p, bool ready)
{
    const region_t *r = &p->region;
    char text[UI_TEXT_SIZE];

    render_text(r, UI_MARGIN, UI_MARGIN, COL_TEXT, "PIGEON-WII  PHASE 2");
    snprintf(text, sizeof text, "FRAMES PLAYED %lu",
             (unsigned long)game.play_frames);
    render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_PLAY_COUNT * UI_LINE,
                COL_TEXT, text);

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
    render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_HELP * UI_LINE, COL_DIM,
                "+ PAUSE   - RESET");
    render_text(r, UI_MARGIN, UI_MARGIN + UI_ROW_HELP2 * UI_LINE, COL_DIM,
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
    }
    players[0].active = true;            /* one player for now */

    for (;;) {
        input_scan();
        for (int i = 0; i < MAX_PLAYERS; i++)
            if (players[i].active) update_player(&players[i]);

        if (players[0].in.down & BTN_HOME) break;

        const bool ready = all_ready();
        update_game(&players[0], ready);

        if (game.state == GAME_CALIBRATION)
            debug_draw(&players[0]);
        else
            draw_play(&players[0], ready);
        render_end_frame();
    }

    render_exit();
    return 0;
}
