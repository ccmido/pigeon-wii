#include "render.h"
#include "tuning.h"

#include <grrlib.h>
#include <ogc/lwp_watchdog.h>

#include "font_png.h"

static GRRLIB_texImg *font;
static u64   window_start;
static int   window_frames;
static float fps;
static volatile u32 display_frame;      /* counted by the video interrupt */
static VIRetraceCallback next_callback;

static void on_retrace(u32 count)
{
    display_frame++;
    if (next_callback != NULL) next_callback(count);
}

void render_init(void)
{
    GRRLIB_Init();
    GRRLIB_SetBackgroundColour(COL_BACKGROUND_R, COL_BACKGROUND_G,
                               COL_BACKGROUND_B, 0xFF);
    font = GRRLIB_LoadTexture(font_png);
    GRRLIB_InitTileSet(font, FONT_W, FONT_H, FONT_FIRST_CHAR);
    GRRLIB_2dMode();
    next_callback = VIDEO_SetPostRetraceCallback(on_retrace);
    window_start = gettime();
}

void render_text(const region_t *r, int x, int y, uint32_t rgba,
                 const char *text)
{
    GRRLIB_Printf(r->x + x, r->y + y, font, rgba, 1, "%s", text);
}

void render_bar(const region_t *r, int x, int y, float value, float range)
{
    const float left = r->x + x, top = r->y + y;
    const float travel = UI_BAR_W - UI_BAR_MARK_W;
    float t = value / range;

    if (t > 1.0f)  t = 1.0f;
    if (t < -1.0f) t = -1.0f;
    GRRLIB_Rectangle(left, top, UI_BAR_W, UI_BAR_H, COL_BAR_BACK, true);
    GRRLIB_Rectangle(left + UI_BAR_W * 0.5f, top, 1.0f, UI_BAR_H,
                     COL_BAR_ZERO, true);
    GRRLIB_Rectangle(left + travel * 0.5f * (t + 1.0f), top, UI_BAR_MARK_W,
                     UI_BAR_H, COL_WARN, true);
}

void render_end_frame(void)
{
    GRRLIB_Render();
    if (++window_frames == FPS_WINDOW_FRAMES) {
        const u64 now = gettime();
        const float ms = (float)ticks_to_millisecs(now - window_start);
        fps = ms > 0.0f ? window_frames * 1000.0f / ms : 0.0f;
        window_start = now;
        window_frames = 0;
    }
}

uint32_t render_frame(void) { return display_frame; }
float    render_fps(void)   { return fps; }

void render_exit(void)
{
    VIDEO_SetPostRetraceCallback(next_callback);
    GRRLIB_FreeTexture(font);
    GRRLIB_Exit();
}
