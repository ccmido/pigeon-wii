/*
 * render_words.c - what the game says, like in a comic: the pigeon speaks in
 * a bubble, everything else stands in boxes. The words are ready pictures
 * (tools/make-words.ps1), because Arabic letters must be joined.
 */
#include "render.h"
#include "render_gx.h"
#include "tuning.h"

#include <grrlib.h>
#include <math.h>

#include "words_png.h"

static GRRLIB_texImg *words;

typedef struct { float x, y; } scale_t;

void render_words_init(void)
{
    words = GRRLIB_LoadTexture(words_png);
    /* parts are scaled around their own middle, not the whole picture's */
    GRRLIB_SetHandle(words, words->w / 2, words->h / 2);
}

void render_words_exit(void) { GRRLIB_FreeTexture(words); }

/* Smaller in a small region; narrower on a wide screen, which stretches. */
static scale_t scale_in(const region_t *r)
{
    const float s = fminf((float)r->w / SCREEN_W, (float)r->h / SCREEN_H);
    return (scale_t){ s * render_squeeze(), s };
}

/* GRRLIB scales a part around its middle. */
static void part(float mid_x, float mid_y, float x, float y, float w, float h,
                 float scale_x, float scale_y, u32 rgba)
{
    GRRLIB_DrawPart(mid_x - w * 0.5f, mid_y - h * 0.5f, x, y, w, h, words, 0,
                    scale_x, scale_y, rgba);
}

/* Draws a number, or only measures it when draw is false. */
static float number(float x, float mid_y, scale_t s, int n, bool draw)
{
    int digits = 1;

    for (int k = n; k >= 10; k /= 10) digits++;
    if (draw)
        for (int i = digits - 1; i >= 0; i--, n /= 10) {
            const words_piece_t *d = &WORDS_DIGITS[n % 10];
            part(x + (i + 0.5f) * WORDS_DIGIT_W * s.x, mid_y, d->x, d->y, d->w,
                 WORDS_LINE_H, s.x, s.y, COL_INK);
        }
    return digits * WORDS_DIGIT_W * s.x;
}

/* One line, from right to left. Returns its width. */
static float line(const words_line_t *l, float right, float mid_y, scale_t s,
                  const int **numbers, bool draw)
{
    float x = right;

    for (int i = 0; i < l->count; i++) {
        const words_piece_t *p = &WORDS_PIECES[l->first + i];
        if (i > 0) x -= WORDS_GAP * s.x;
        if (p->w == 0) {
            const int n = *(*numbers)++;
            x -= number(0, 0, s, n, false);
            if (draw) number(x, mid_y, s, n, true);
        } else {
            x -= p->w * s.x;
            if (draw)
                part(x + p->w * s.x * 0.5f, mid_y, p->x, p->y, p->w,
                     WORDS_LINE_H, s.x, s.y, COL_INK);
        }
    }
    return right - x;
}

static float widest(const words_message_t *m, scale_t s, const int *numbers)
{
    float w = 0;

    for (int i = 0; i < m->count; i++)
        w = fmaxf(w, line(&WORDS_LINES[m->first + i], 0, 0, s, &numbers, false));
    return w;
}

static void lines(const words_message_t *m, float mid_x, float mid_y, scale_t s,
                  const int *numbers)
{
    for (int i = 0; i < m->count; i++) {
        const words_line_t *l = &WORDS_LINES[m->first + i];
        const int *same = numbers;
        const float w = line(l, 0, 0, s, &same, false);
        line(l, floorf(mid_x + w * 0.5f),
             floorf(mid_y + (i - (m->count - 1) * 0.5f) * WORDS_PITCH * s.y), s,
             &numbers, true);
    }
}

/* A filled box. The corners are quarters of the disc; 0 makes them sharp. */
static void box(float x0, float y0, float x1, float y1, float rx, float ry,
                u32 rgba)
{
    const float half = WORDS_DISC_W * 0.5f;

    if (rx > 0)
        for (int i = 0; i < 4; i++) {
            const bool right = i & 1, low = i & 2;
            part(right ? x1 - rx * 0.5f : x0 + rx * 0.5f,
                 low ? y1 - ry * 0.5f : y0 + ry * 0.5f,
                 WORDS_DISC_AT + (right ? half : 0),
                 WORDS_DISC_AT + (low ? half : 0), half, half, rx / half,
                 ry / half, rgba);
        }
    GRRLIB_Rectangle(x0 + rx, y0, x1 - x0 - 2 * rx, y1 - y0, rgba, true);
    if (rx > 0) {
        GRRLIB_Rectangle(x0, y0 + ry, rx, y1 - y0 - 2 * ry, rgba, true);
        GRRLIB_Rectangle(x1 - rx, y0 + ry, rx, y1 - y0 - 2 * ry, rgba, true);
    }
}

static void tail(float x, float y, float half_base, float tip_x, float tip_y,
                 u32 rgba)
{
    const guVector v[3] = { { x - half_base, y, 0 }, { tip_x, tip_y, 0 },
                            { x + half_base, y, 0 } };
    const u32 col[3] = { rgba, rgba, rgba };

    GRRLIB_NGoneFilled(v, col, 3);
}

void render_box(const region_t *r, int x, int y, int w, words_t what,
                const int *numbers)
{
    const words_message_t *m = &WORDS_MESSAGES[what];
    const scale_t s = scale_in(r);
    const float mid_x = floorf(r->x + (float)x * r->w / SCREEN_W);
    const float mid_y = floorf(r->y + (float)y * r->h / SCREEN_H);
    const float half_w = floorf(fmaxf((float)w * r->w / SCREEN_W,
                         widest(m, s, numbers) + 2 * BOX_PAD_X * s.x) * 0.5f);
    const float half_h = floorf((m->count * WORDS_PITCH * 0.5f + BOX_PAD_Y)
                                * s.y);

    box(mid_x - half_w, mid_y - half_h, mid_x + half_w, mid_y + half_h, 0, 0,
        COL_INK);
    box(mid_x - half_w + BOX_LINE, mid_y - half_h + BOX_LINE,
        mid_x + half_w - BOX_LINE, mid_y + half_h - BOX_LINE, 0, 0, COL_BOX);
    lines(m, mid_x, mid_y, s, numbers);
}

void render_say(const region_t *r, const pigeon_t *who, words_t what,
                const int *numbers)
{
    const words_message_t *m = &WORDS_MESSAGES[what];
    const scale_t s = scale_in(r);
    const float rx = floorf(BUBBLE_ROUND * s.x), ry = floorf(BUBBLE_ROUND * s.y);
    const float half_w = floorf(widest(m, s, numbers) * 0.5f
                                + BUBBLE_PAD_X * s.x);
    const float height = floorf((m->count * WORDS_PITCH + 2 * BUBBLE_PAD_Y)
                                * s.y);
    const float mid_x = floorf(r->x + r->w * 0.5f);
    const float y1 = floorf(r->y + r->h - UI_MARGIN * s.y), y0 = y1 - height;
    const float x0 = mid_x - half_w, x1 = mid_x + half_w;
    float tip_x, tip_y;

    /* The tail reaches for the pigeon, but it is never longer than this and
     * never points into the bubble. */
    render_on_screen(r, who, &tip_x, &tip_y);
    tip_y += BUBBLE_TAIL_BELOW * s.y;
    const float base_x = floorf(fmaxf(x0 + rx + BUBBLE_TAIL_HALF * s.x,
                                fminf(x1 - rx - BUBBLE_TAIL_HALF * s.x,
                                      tip_x + BUBBLE_TAIL_ASIDE * s.x)));
    tip_x = fmaxf(base_x - BUBBLE_TAIL_LONGEST * s.x,
                  fminf(base_x + BUBBLE_TAIL_LONGEST * s.x, tip_x));
    tip_y = fmaxf(y0 - BUBBLE_TAIL_LONGEST * s.y,
                  fminf(y0 - BUBBLE_TAIL_SHORTEST * s.y, tip_y));

    tail(base_x, y0 + BUBBLE_LINE, BUBBLE_TAIL_HALF * s.x, tip_x, tip_y, COL_INK);
    box(x0, y0, x1, y1, rx, ry, COL_INK);
    box(x0 + BUBBLE_LINE, y0 + BUBBLE_LINE, x1 - BUBBLE_LINE, y1 - BUBBLE_LINE,
        rx - BUBBLE_LINE, ry - BUBBLE_LINE, COL_PAPER);
    tail(base_x, y0 + BUBBLE_LINE + 1,
         (BUBBLE_TAIL_HALF - BUBBLE_TAIL_LINE) * s.x,
         tip_x + (base_x - tip_x) * BUBBLE_TAIL_INSIDE,
         tip_y + (y0 - tip_y) * BUBBLE_TAIL_INSIDE, COL_PAPER);
    lines(m, mid_x, (y0 + y1) * 0.5f, s, numbers);
}
