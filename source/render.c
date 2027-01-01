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

void render_line(const region_t *r, float x0, float y0, float x1, float y1,
                 uint32_t rgba)
{
    for (int i = 0; i < UI_LINE_THICKNESS; i++)
        GRRLIB_Line(r->x + x0, r->y + y0 + i, r->x + x1, r->y + y1 + i, rgba);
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
