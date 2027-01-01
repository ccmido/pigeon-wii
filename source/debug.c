#include "debug.h"
#include "record.h"
#include "tuning.h"

#include <stdio.h>
#include <string.h>

static rec_kind_t kind = REC_RIGHT;
static bool       saving_shown;          /* "SAVING" reached the screen */

static const struct { uint32_t btn; const char *name; } BUTTON_NAMES[] = {
    { BTN_A, "A" },       { BTN_B, "B" },       { BTN_1, "1" },
    { BTN_2, "2" },       { BTN_PLUS, "+" },    { BTN_MINUS, "-" },
    { BTN_HOME, "HOME" }, { BTN_UP, "UP" },     { BTN_DOWN, "DOWN" },
    { BTN_LEFT, "LEFT" }, { BTN_RIGHT, "RIGHT" },
    { BTN_Z, "Z" },       { BTN_C, "C" },
};

void debug_update(const input_t *in, uint32_t frame)
{
    /* The SD write blocks, so draw "SAVING" first and write a frame later. */
    if (record_state() == REC_SAVE_PENDING) {
        if (saving_shown) {
            record_save();
            saving_shown = false;
        }
        return;
    }

    if (in->down & BTN_A) {
        if (record_busy())                            record_stop();
        else if (in->remote_ok && in->nunchuk_ok)     record_start(kind);
    } else if (!record_busy()) {
        if (in->down & BTN_RIGHT) kind = (kind + 1) % REC_KIND_COUNT;
        if (in->down & BTN_LEFT)
            kind = (kind + REC_KIND_COUNT - 1) % REC_KIND_COUNT;
    }
    record_update(in, frame);
}

void debug_leave(void)
{
    record_cancel();
}

static void text_at(const region_t *r, int x, int row, uint32_t rgba,
                    const char *text)
{
    render_text(r, x, UI_MARGIN + row * UI_LINE, rgba, text);
}

static void draw_hand(const region_t *r, int row, const char *name, bool ok,
                      const gvec_t *g)
{
    const float v[3] = { g->x, g->y, g->z };
    char text[UI_TEXT_SIZE];

    snprintf(text, sizeof text, "%-19s%s", name, ok ? "CONNECTED" : "NOT FOUND");
    text_at(r, UI_MARGIN, row, ok ? COL_GOOD : COL_BAD, text);
    for (int i = 0; i < 3; i++) {
        const int line = row + 1 + i;
        snprintf(text, sizeof text, "%c  %+6.2f", 'X' + i, (double)v[i]);
        text_at(r, UI_MARGIN, line, ok ? COL_TEXT : COL_DIM, text);
        render_bar(r, UI_VALUE_X, UI_MARGIN + line * UI_LINE, v[i],
                   DEBUG_BAR_RANGE_G);
    }
}

static void draw_buttons(const region_t *r, uint32_t held)
{
    char text[UI_TEXT_SIZE] = "BUTTONS:";
    size_t used = strlen(text);

    for (size_t i = 0; i < sizeof BUTTON_NAMES / sizeof BUTTON_NAMES[0]; i++) {
        const size_t need = strlen(BUTTON_NAMES[i].name) + 1;
        if (!(held & BUTTON_NAMES[i].btn) || used + need >= sizeof text)
            continue;
        snprintf(text + used, sizeof text - used, " %s", BUTTON_NAMES[i].name);
        used += need;
    }
    text_at(r, UI_MARGIN, UI_ROW_BUTTONS, COL_TEXT, text);
}

static void draw_recording(const region_t *r)
{
    const int seconds = (record_frames_left() + FRAMES_PER_SECOND - 1)
                        / FRAMES_PER_SECOND;
    uint32_t colour = COL_DIM;
    char text[UI_TEXT_SIZE];

    snprintf(text, sizeof text, "REC: %s (%d/%d)",
             record_kind_name(kind), (int)kind + 1, (int)REC_KIND_COUNT);
    text_at(r, UI_MARGIN, UI_ROW_REC, COL_TEXT, text);

    switch (record_state()) {
    case REC_COUNTDOWN:
        snprintf(text, sizeof text, "GET READY %d", seconds);
        colour = COL_WARN;
        break;
    case REC_RUNNING:
        snprintf(text, sizeof text, "RECORDING %d   A STOP", seconds);
        colour = COL_BAD;
        break;
    case REC_SAVE_PENDING:
        snprintf(text, sizeof text, "SAVING");
        colour = COL_WARN;
        saving_shown = true;
        break;
    case REC_SAVED:
        snprintf(text, sizeof text, "SAVED %.20s", record_last_file());
        colour = COL_GOOD;
        break;
    case REC_CANCELLED:
        snprintf(text, sizeof text, "CANCELLED, NOT SAVED");
        colour = COL_WARN;
        break;
    case REC_NO_SD:
        snprintf(text, sizeof text, "NO SD CARD");
        colour = COL_BAD;
        break;
    case REC_ERROR:
        snprintf(text, sizeof text, "SAVE FAILED");
        colour = COL_BAD;
        break;
    default:
        snprintf(text, sizeof text, "SD OK");
        break;
    }
    text_at(r, UI_MARGIN, UI_ROW_REC_STATE, colour, text);
}

void debug_draw(const region_t *r, const input_t *in)
{
    char text[UI_TEXT_SIZE];

    text_at(r, UI_MARGIN, UI_ROW_TITLE, COL_TEXT, "CALIBRATION");
    snprintf(text, sizeof text, "FPS %.0f", (double)render_fps());
    text_at(r, UI_FPS_X, UI_ROW_TITLE, COL_TEXT, text);

    draw_hand(r, UI_ROW_REMOTE, "WII REMOTE (RIGHT)", in->remote_ok,
              &in->remote_g);
    draw_hand(r, UI_ROW_NUNCHUK, "NUNCHUK (LEFT)", in->nunchuk_ok,
              &in->nunchuk_g);
    draw_buttons(r, in->held);
    text_at(r, UI_MARGIN, UI_ROW_FLAPS, COL_DIM, "FLAPS / THRESHOLDS: PHASE 2");
    draw_recording(r);
    text_at(r, UI_MARGIN, UI_ROW_HELP, COL_DIM, "LEFT/RIGHT KIND   A RECORD");
    text_at(r, UI_MARGIN, UI_ROW_HELP2, COL_DIM, "1 BACK   HOME EXIT");
}
