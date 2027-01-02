#include "render.h"
#include "render_gx.h"
#include "tuning.h"
#include "world.h"

#include <grrlib.h>
#include <math.h>
#include <ogc/conf.h>
#include <ogc/lwp_watchdog.h>

#include "font_png.h"

static GRRLIB_texImg *font;
static Mtx   view;                      /* of the camera in use */
static float aspect, lens_aspect;       /* of the screen, of the region */
static u64   window_start;
static int   window_frames;
static float fps, lowest_fps;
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
    aspect = CONF_GetAspectRatio() == CONF_ASPECT_16_9 ? ASPECT_WIDE
                                                       : ASPECT_NORMAL;
    font = GRRLIB_LoadTexture(font_png);
    GRRLIB_InitTileSet(font, FONT_W, FONT_H, FONT_FIRST_CHAR);
    render_words_init();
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

float render_squeeze(void) { return ASPECT_NORMAL / aspect; }

/* Where a pigeon is on the screen, seen by the camera of the last world. */
void render_on_screen(const region_t *r, const pigeon_t *p, float *x, float *y)
{
    float at[3];

    for (int i = 0; i < 3; i++)
        at[i] = view[i][0] * p->x + view[i][1] * p->y + view[i][2] * p->z
                + view[i][3];
    const float far = fmaxf(VIEW_NEAR, -at[2])
                      * tanf(VIEW_FOV * 0.5f / DEGREES_PER_RADIAN);
    *x = r->x + r->w * 0.5f * (1.0f + at[0] / (far * lens_aspect));
    *y = r->y + r->h * 0.5f * (1.0f - at[1] / far);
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

/* GRRLIB always uses a 4:3 lens, so the lens is set again here (N-2). */
void render_begin_3d(bool normals)
{
    Mtx44 lens;

    GRRLIB_3dMode(VIEW_NEAR, VIEW_FAR, VIEW_FOV, false, normals);
    guPerspective(lens, VIEW_FOV, lens_aspect, VIEW_NEAR, VIEW_FAR);
    GX_LoadProjectionMtx(lens, GX_PERSPECTIVE);
    GX_SetCullMode(GX_CULL_NONE);
}

void render_load_model(Mtx model)
{
    Mtx placed, inverse, normal;

    guMtxConcat(view, model, placed);
    GX_LoadPosMtxImm(placed, GX_PNMTX0);
    guMtxInverse(placed, inverse);
    guMtxTranspose(inverse, normal);
    GX_LoadNrmMtxImm(normal, GX_PNMTX0);
}

static void draw_ground(void)
{
    const float w = WORLD_HALF_SIZE;
    const int lines = (int)(2.0f * WORLD_HALF_SIZE / GRID_STEP) + 1;

    /* Painted in order without depth, so the grid never flickers. */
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
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
}

static u32 box_colour(float height)
{
    return height < BOX_COLOUR_8  ? COL_BOX_3
         : height < BOX_COLOUR_15 ? COL_BOX_8
         : height < BOX_COLOUR_25 ? COL_BOX_15
         : height < BOX_COLOUR_40 ? COL_BOX_25 : COL_BOX_40;
}

/* A box standing on the ground, striped every BOX_STRIPE metres so that its
 * height can be counted. */
static void draw_box(float half_x, float half_z, float height, u32 col)
{
    static const float SIDE[4][2] = { {-1,-1}, {1,-1}, {1,1}, {-1,1} };
    static const float LIGHT[4] = { 0.7f, 0.85f, 0.95f, 0.6f };
    const int stripes = (int)ceilf(height / BOX_STRIPE);

    GX_Begin(GX_QUADS, GX_VTXFMT0, (stripes * 4 + 1) * 4);
    for (int k = 0; k < stripes; k++) {
        const float y0 = k * BOX_STRIPE;
        const float y1 = k == stripes - 1 ? height : y0 + BOX_STRIPE;
        for (int i = 0; i < 4; i++) {
            const float *a = SIDE[i], *b = SIDE[(i + 1) % 4];
            const u32 c = shade(col, k % 2 ? LIGHT[i] * BOX_STRIPE_SHADE
                                           : LIGHT[i]);
            vertex(a[0] * half_x, y0, a[1] * half_z, c);
            vertex(b[0] * half_x, y0, b[1] * half_z, c);
            vertex(b[0] * half_x, y1, b[1] * half_z, c);
            vertex(a[0] * half_x, y1, a[1] * half_z, c);
        }
    }
    for (int i = 0; i < 4; i++)
        vertex(SIDE[i][0] * half_x, height, SIDE[i][1] * half_z, col);
    GX_End();
}

static void stand_at(float x, float y, float z, float turn)
{
    Mtx at;

    guMtxRotDeg(at, 'y', turn);
    guMtxTransApply(at, at, x, y, z);
    render_load_model(at);
}

static void draw_boxes(void)
{
    int count;
    const world_object_t *o = world_objects(&count);

    for (; count-- > 0; o++) {
        const float half = o->width * 0.5f;
        if (o->kind != OBJECT_BOX) continue;
        stand_at(o->x, 0.0f, o->z, o->turn);
        draw_box(half, half, o->height, box_colour(o->height));
    }
}

static void draw_items(const camera_t *c)
{
    int count;
    const item_t *o = world_items(&count);

    for (; count-- > 0; o++) {
        if (o->back_in > 0 ||
            fabsf(o->x - c->x) + fabsf(o->z - c->z) > SMALL_OBJECT_RANGE)
            continue;
        stand_at(o->x, o->y, o->z, o->turn);
        if (o->kind == OBJECT_GRAIN) {
            draw_box(GRAIN_WIDTH * 0.5f, GRAIN_WIDTH * 0.3f, GRAIN_HEIGHT,
                     COL_GRAIN);
            continue;
        }
        draw_box(TWIG_LENGTH * 0.5f, TWIG_THICKNESS * 0.5f, TWIG_THICKNESS,
                 COL_TWIG);
        stand_at(o->x, o->y, o->z, o->turn + BRANCH_TURN);
        draw_box(TWIG_LENGTH * BRANCH_LENGTH * 0.5f,
                 TWIG_THICKNESS * BRANCH_THICKNESS * 0.5f,
                 TWIG_THICKNESS * BRANCH_THICKNESS, COL_TWIG);
    }
}

/* Limits the drawing to one player's part of the screen (N-4). */
static void use_region(const region_t *r)
{
    const float sx = (float)rmode->fbWidth / SCREEN_W;
    const float sy = (float)rmode->efbHeight / SCREEN_H;

    GX_SetViewport(r->x * sx, r->y * sy, r->w * sx, r->h * sy, 0.0f, 1.0f);
    GX_SetScissor((u32)(r->x * sx), (u32)(r->y * sy), (u32)(r->w * sx),
                  (u32)(r->h * sy));
}

void render_world(const region_t *r, const camera_t *c)
{
    const GXColor sky = { COL_SKY >> 24, (COL_SKY >> 16) & 0xFF,
                          (COL_SKY >> 8) & 0xFF, 0xFF };
    guVector eye, up = { 0.0f, 1.0f, 0.0f };
    guVector look = { c->x, c->y + BODY_HEIGHT, c->z };
    Mtx whole;

    use_region(r);
    lens_aspect = aspect * ((float)r->w / SCREEN_W) / ((float)r->h / SCREEN_H);
    camera_eye(c, &eye.x, &eye.y, &eye.z);
    guLookAt(view, &eye, &up, &look);
    GRRLIB_Camera3dSettings(eye.x, eye.y, eye.z, up.x, up.y, up.z,
                            look.x, look.y, look.z);
    render_begin_3d(false);
    GX_SetFog(GX_FOG_PERSP_LIN, FOG_START, FOG_END, VIEW_NEAR, VIEW_FAR, sky);
    guMtxIdentity(whole);
    render_load_model(whole);
    draw_ground();
    draw_boxes();
    draw_items(c);
}

void render_world_end(void)
{
    const GXColor none = { 0, 0, 0, 0 };
    const region_t whole = { 0, 0, SCREEN_W, SCREEN_H };

    GX_SetFog(GX_FOG_NONE, 0.0f, 1.0f, VIEW_NEAR, VIEW_FAR, none);
    use_region(&whole);
    GRRLIB_2dMode();
}

void render_end_frame(void)
{
    GRRLIB_Render();
    if (++window_frames == FPS_WINDOW_FRAMES) {
        const u64 now = gettime();
        const float ms = (float)ticks_to_millisecs(now - window_start);
        fps = ms > 0.0f ? window_frames * 1000.0f / ms : 0.0f;
        if (lowest_fps <= 0.0f || fps < lowest_fps) lowest_fps = fps;
        window_start = now;
        window_frames = 0;
    }
}

uint32_t render_frame(void) { return display_frame; }
float    render_fps(void)   { return fps; }
float    render_fps_lowest(void) { return lowest_fps; }

void render_fps_restart(void)
{
    lowest_fps = 0.0f;
    window_frames = 0;
    window_start = gettime();
}

void render_exit(void)
{
    VIDEO_SetPostRetraceCallback(next_callback);
    render_words_exit();
    GRRLIB_FreeTexture(font);
    GRRLIB_Exit();
}
