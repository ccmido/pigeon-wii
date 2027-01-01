#include "render.h"
#include "tuning.h"
#include "world.h"

#include <grrlib.h>
#include <math.h>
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
    render_background(COL_SKY);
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

void render_background(uint32_t rgba)
{
    GRRLIB_SetBackgroundColour(rgba >> 24, (rgba >> 16) & 0xFF,
                               (rgba >> 8) & 0xFF, rgba & 0xFF);
}

/* Darkens a 0xRRGGBBAA colour by a factor between 0 and 1. */
static u32 shade(u32 rgba, float k)
{
    const u32 r = (u32)(((rgba >> 24) & 0xFF) * k);
    const u32 g = (u32)(((rgba >> 16) & 0xFF) * k);
    const u32 b = (u32)(((rgba >> 8) & 0xFF) * k);
    return (r << 24) | (g << 16) | (b << 8) | (rgba & 0xFF);
}

static void vertex(float x, float y, float z, u32 col)
{
    GX_Position3f32(x, y, z);
    GX_Color1u32(col);
}

static guVector add(guVector a, guVector b, float k)
{
    const guVector v = { a.x + b.x * k, a.y + b.y * k, a.z + b.z * k };
    return v;
}

static guVector cross(guVector a, guVector b)
{
    const guVector v = { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                         a.x * b.y - a.y * b.x };
    return v;
}

static void quad(guVector a, guVector b, guVector c, guVector d, u32 col)
{
    vertex(a.x, a.y, a.z, col);
    vertex(b.x, b.y, b.z, col);
    vertex(c.x, c.y, c.z, col);
    vertex(d.x, d.y, d.z, col);
}

/* A face centred on c, with half sides u and v. */
static void face(guVector c, guVector u, guVector v, float hu, float hv, u32 col)
{
    quad(add(add(c, u, hu), v, hv), add(add(c, u, -hu), v, hv),
         add(add(c, u, -hu), v, -hv), add(add(c, u, hu), v, -hv), col);
}

static void draw_ground(const pigeon_t *p)
{
    const float w = WORLD_HALF_SIZE, s = BODY_HALF;
    const int lines = (int)(2.0f * WORLD_HALF_SIZE / GRID_STEP) + 1;

    /* Painted in order without depth, so grid and shadow never flicker. */
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
    vertex(-w, 0, -w, COL_GROUND); vertex(w, 0, -w, COL_GROUND);
    vertex(w, 0, w, COL_GROUND);   vertex(-w, 0, w, COL_GROUND);
    GX_End();

    GX_SetLineWidth(GRID_LINE_WIDTH, GX_TO_ZERO);
    GX_Begin(GX_LINES, GX_VTXFMT0, lines * 4);
    for (int i = 0; i < lines; i++) {
        const float at = -w + i * GRID_STEP;
        vertex(at, 0, -w, COL_GRID); vertex(at, 0, w, COL_GRID);
        vertex(-w, 0, at, COL_GRID); vertex(w, 0, at, COL_GRID);
    }
    GX_End();

    GX_Begin(GX_QUADS, GX_VTXFMT0, 4);
    vertex(p->x - s, 0, p->z - s, COL_SHADOW);
    vertex(p->x + s, 0, p->z - s, COL_SHADOW);
    vertex(p->x + s, 0, p->z + s, COL_SHADOW);
    vertex(p->x - s, 0, p->z + s, COL_SHADOW);
    GX_End();
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
}

/* side is +1 for the right wing. A raised hand (negative tilt) lifts the tip. */
static void draw_wing(guVector c, guVector right, guVector up, guVector fwd,
                      float side, float tilt)
{
    const float a = -tilt / DEGREES_PER_RADIAN;
    const guVector root = add(c, right, side * BODY_HALF);
    const guVector tip = add(add(root, right, side * WING_LENGTH * cosf(a)),
                             up, WING_LENGTH * sinf(a));
    quad(add(root, fwd, WING_HALF_DEPTH), add(tip, fwd, WING_HALF_DEPTH),
         add(tip, fwd, -WING_HALF_DEPTH), add(root, fwd, -WING_HALF_DEPTH),
         COL_WING);
}

static void draw_pigeon(const pigeon_t *p, float wing_right, float wing_left)
{
    const float h = p->heading / DEGREES_PER_RADIAN;
    const float t = p->pitch / DEGREES_PER_RADIAN;
    const float b = p->bank / DEGREES_PER_RADIAN;
    const float s = BODY_HALF;
    const guVector c = { p->x, p->y + BODY_HALF, p->z };
    const guVector fwd = { -sinf(h) * cosf(t), sinf(t), -cosf(h) * cosf(t) };
    const guVector flat_right = { cosf(h), 0.0f, -sinf(h) };
    const guVector flat_up = cross(flat_right, fwd);
    const guVector zero = { 0.0f, 0.0f, 0.0f };
    /* left wing down is a positive bank */
    const guVector right = add(add(zero, flat_right, cosf(b)), flat_up, sinf(b));
    const guVector up = cross(right, fwd);

    GX_Begin(GX_QUADS, GX_VTXFMT0, 8 * 4);
    face(add(c, up, s), right, fwd, s, s, COL_BODY);
    face(add(c, up, -s), right, fwd, s, s, shade(COL_BODY, SHADE_DARK));
    face(add(c, fwd, s), right, up, s, s, COL_WARN);          /* front */
    face(add(c, fwd, -s), right, up, s, s, shade(COL_BODY, SHADE_SIDE));
    face(add(c, right, s), fwd, up, s, s, shade(COL_BODY, SHADE_DARK));
    face(add(c, right, -s), fwd, up, s, s, shade(COL_BODY, SHADE_DARK));
    draw_wing(c, right, up, fwd, 1.0f, wing_right);
    draw_wing(c, right, up, fwd, -1.0f, wing_left);
    GX_End();
}

void render_world(const region_t *r, view_t *view, const pigeon_t *p,
                  float wing_right, float wing_left)
{
    (void)r;                             /* split screen comes later (N-4) */
    view->heading = wrap_degrees(view->heading + VIEW_TURN_SMOOTHING
                                 * wrap_degrees(p->heading - view->heading));
    const float h = view->heading / DEGREES_PER_RADIAN;

    GRRLIB_Camera3dSettings(p->x + sinf(h) * VIEW_DISTANCE, p->y + VIEW_HEIGHT,
                            p->z + cosf(h) * VIEW_DISTANCE, 0, 1, 0,
                            p->x, p->y + BODY_HALF, p->z);
    GRRLIB_3dMode(VIEW_NEAR, VIEW_FAR, VIEW_FOV, false, false);
    GRRLIB_ObjectView(0, 0, 0, 0, 0, 0, 1, 1, 1);
    GX_SetCullMode(GX_CULL_NONE);
    draw_ground(p);
    draw_pigeon(p, wing_right, wing_left);
    GRRLIB_2dMode();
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
