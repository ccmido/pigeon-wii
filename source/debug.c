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

/* Rows the arrows can edit. */
typedef enum { EDIT_KIND, EDIT_THRESHOLD_R, EDIT_THRESHOLD_L, EDIT_REF_R,
               EDIT_REF_L, EDIT_REST, EDIT_COUNT } edit_row_t;

static edit_row_t row;
static int        held_frames;           /* left or right held, for repeat */

void debug_defaults(player_t *p)
{
    const flap_params_t right = { FLAP_THRESHOLD, FLAP_REF_REMOTE,
                                  FLAP_REST_FRAMES };
    const flap_params_t left  = { FLAP_THRESHOLD, FLAP_REF_NUNCHUK,
                                  FLAP_REST_FRAMES };
    p->right.params = right;
    p->left.params = left;
    p->right.count = p->left.count = 0;
    p->right.last_strength = p->left.last_strength = 0.0f;
}

static float step_value(float v, float step, float min, float max)
{
    v += step;
    return v < min ? min : v > max ? max : v;
}

static void edit(player_t *p, int dir)
{
    flap_params_t *r = &p->right.params, *l = &p->left.params;
    flap_params_t *side = row == EDIT_THRESHOLD_R || row == EDIT_REF_R ? r : l;

    switch (row) {
    case EDIT_KIND:
        kind = (kind + REC_KIND_COUNT + dir) % REC_KIND_COUNT;
        break;
    case EDIT_THRESHOLD_R:
    case EDIT_THRESHOLD_L:
        side->threshold = step_value(side->threshold, dir * EDIT_THRESHOLD_STEP,
                                     EDIT_THRESHOLD_MIN, EDIT_THRESHOLD_MAX);
        break;
    case EDIT_REF_R:
    case EDIT_REF_L:
        side->strength_ref = step_value(side->strength_ref, dir * EDIT_REF_STEP,
                                        EDIT_REF_MIN, EDIT_REF_MAX);
        break;
    default:
        r->rest_frames += dir;
        if (r->rest_frames < EDIT_REST_MIN) r->rest_frames = EDIT_REST_MIN;
        if (r->rest_frames > EDIT_REST_MAX) r->rest_frames = EDIT_REST_MAX;
        l->rest_frames = r->rest_frames;
        break;
    }
}

static void update_edit(player_t *p)
{
    const input_t *in = &p->in;

    if (in->down & BTN_DOWN) row = (row + 1) % EDIT_COUNT;
    if (in->down & BTN_UP)   row = (row + EDIT_COUNT - 1) % EDIT_COUNT;

    if (in->down & (BTN_LEFT | BTN_RIGHT))      held_frames = 0;
    else if (in->held & (BTN_LEFT | BTN_RIGHT)) held_frames++;
    else return;

    const bool repeat = row != EDIT_KIND && held_frames >= EDIT_REPEAT_DELAY
                        && held_frames % EDIT_REPEAT_EVERY == 0;
    if (held_frames == 0 || repeat)
        edit(p, in->held & BTN_RIGHT ? 1 : -1);
}

void debug_update(player_t *p, uint32_t frame)
{
    const input_t *in = &p->in;

    /* The SD write blocks, so draw "SAVING" first and write a frame later. */
    if (record_state() == REC_SAVE_PENDING) {
        if (saving_shown) {
            record_save();
            saving_shown = false;
        }
        return;
    }

    if (in->down & BTN_2) {
        flap_set_level(&p->right);
        flap_set_level(&p->left);
    }
    if (in->down & BTN_A) {
        if (record_busy())                            record_stop();
        else if (in->remote_ok && in->nunchuk_ok)     record_start(kind);
    } else if (!record_busy()) {
        if (in->down & BTN_MINUS) debug_defaults(p);
        update_edit(p);
    }
    record_update(in, frame);
}

void debug_leave(void)
{
    record_cancel();
}

/* in the order of pigeon_mode_t */
static const char *const MODES[] = { "GROUND", "FLAP", "GLIDE", "DIVE",
                                     "LAND" };

static void text_at(const region_t *r, int x, int row, uint32_t rgba,
                    const char *text)
{
    render_text(r, x, UI_MARGIN + row * UI_LINE, rgba, text);
}

static void draw_hand(const region_t *r, int at, const char *name, bool ok,
                      const gvec_t *g, const flap_t *wing)
{
    char text[UI_TEXT_SIZE];

    snprintf(text, sizeof text, "%-19s%s", name, ok ? "CONNECTED" : "NOT FOUND");
    text_at(r, UI_MARGIN, at, ok ? COL_GOOD : COL_BAD, text);
    snprintf(text, sizeof text, "X%+6.2f Y%+6.2f Z%+6.2f",
             (double)g->x, (double)g->y, (double)g->z);
    text_at(r, UI_MARGIN, at + 1, ok ? COL_TEXT : COL_DIM, text);
    snprintf(text, sizeof text, "FLAPS %-4lu LAST %4.2f TILT %+4.0f",
             (unsigned long)wing->count, (double)wing->last_strength,
             (double)flap_tilt(wing));
    text_at(r, UI_MARGIN, at + 2, wing->in_stroke ? COL_WARN : COL_TEXT, text);
}

/* side is +1 for the right wing, -1 for the left. A raised hand (nose up,
 * negative tilt) draws the wing tip higher. */
static void draw_wing(const region_t *r, const flap_t *wing, int side)
{
    const float x = r->w * 0.5f + side * UI_WING_BODY;
    const float y = UI_MARGIN + UI_ROW_WINGS * UI_LINE + FONT_H * 0.5f;
    float t = flap_tilt(wing) / UI_WING_FULL_TILT;

    if (t > 1.0f)  t = 1.0f;
    if (t < -1.0f) t = -1.0f;
    render_line(r, x, y, x + side * UI_WING_SPAN, y + t * UI_WING_RISE,
                wing->in_stroke ? COL_WARN : COL_TEXT);
}

static void draw_stick(const region_t *r, const input_t *in)
{
    char text[UI_TEXT_SIZE];

    snprintf(text, sizeof text, "STICK %+5.2f %+5.2f", (double)in->stick.x,
             (double)in->stick.y);
    text_at(r, UI_STICK_X, UI_ROW_NUNCHUK + 1, COL_TEXT, text);
}

static void draw_edit(const region_t *r, const player_t *p)
{
    const flap_params_t *pr = &p->right.params, *pl = &p->left.params;
    char text[UI_TEXT_SIZE];

    for (int i = 0; i < EDIT_COUNT; i++) {
        const char mark = i == (int)row ? '-' : ' ';
        switch ((edit_row_t)i) {
        case EDIT_KIND:
            snprintf(text, sizeof text, "%c REC KIND         %s (%d/%d)", mark,
                     record_kind_name(kind), (int)kind + 1, (int)REC_KIND_COUNT);
            break;
        case EDIT_THRESHOLD_R:
            snprintf(text, sizeof text, "%c THRESHOLD RIGHT  %.2f", mark,
                     (double)pr->threshold);
            break;
        case EDIT_THRESHOLD_L:
            snprintf(text, sizeof text, "%c THRESHOLD LEFT   %.2f", mark,
                     (double)pl->threshold);
            break;
        case EDIT_REF_R:
            snprintf(text, sizeof text, "%c STRENGTH RIGHT   %.2f", mark,
                     (double)pr->strength_ref);
            break;
        case EDIT_REF_L:
            snprintf(text, sizeof text, "%c STRENGTH LEFT    %.2f", mark,
                     (double)pl->strength_ref);
            break;
        default:
            snprintf(text, sizeof text, "%c REST             %d", mark,
                     pr->rest_frames);
            break;
        }
        text_at(r, UI_MARGIN, UI_ROW_EDIT + i,
                i == (int)row ? COL_WARN : COL_TEXT, text);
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

void debug_draw(const player_t *p)
{
    const region_t *r = &p->region;
    const input_t *in = &p->in;
    char text[UI_TEXT_SIZE];

    text_at(r, UI_MARGIN, UI_ROW_TITLE, COL_TEXT, "CALIBRATION");
    snprintf(text, sizeof text, "FPS %.0f", (double)render_fps());
    text_at(r, UI_FPS_X, UI_ROW_TITLE, COL_TEXT, text);
    text_at(r, UI_MODE_X, UI_ROW_TITLE, COL_TEXT, MODES[p->pigeon.mode]);

    draw_hand(r, UI_ROW_REMOTE, "WII REMOTE (RIGHT)", in->remote_ok,
              &in->remote_g, &p->right);
    draw_hand(r, UI_ROW_NUNCHUK, "NUNCHUK (LEFT)", in->nunchuk_ok,
              &in->nunchuk_g, &p->left);
    draw_wing(r, &p->right, 1);
    draw_wing(r, &p->left, -1);
    draw_stick(r, &p->in);
    draw_edit(r, p);
    draw_recording(r);
    draw_buttons(r, in->held);
    text_at(r, UI_MARGIN, UI_ROW_HELP2, COL_DIM, "A REC  2 LEVEL  - RESET  1 BACK");
}
