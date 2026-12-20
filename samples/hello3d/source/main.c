/*
 * hello3d - phase 0 toolchain check for pigeon-wii.
 *
 * Proves that devkitPPC, libogc and GRRLIB build a working .dol, and that
 * buttons from a Wii Remote and a Nunchuk reach the program in Dolphin.
 * This is not game code.
 *
 * Controls (channel 0):
 *   A       change the cube colour
 *   B       "peck": the cube dips down while held
 *   Z       (Nunchuk) spin faster while held
 *   HOME    exit
 */
#include <grrlib.h>
#include <wiiuse/wpad.h>
#include <stdbool.h>
#include <stdlib.h>

#include "font_png.h"

#define SCREEN_W 640

static const u32 CUBE_COLOURS[] = { 0xE0E0E0FF, 0x6FA8DCFF, 0x93C47DFF, 0xF6B26BFF };
#define CUBE_COLOUR_COUNT (sizeof(CUBE_COLOURS) / sizeof(CUBE_COLOURS[0]))

/* Darken a 0xRRGGBBAA colour by a factor between 0 and 1. */
static u32 shade(u32 rgba, f32 k)
{
    u32 r = (u32)(((rgba >> 24) & 0xFF) * k);
    u32 g = (u32)(((rgba >> 16) & 0xFF) * k);
    u32 b = (u32)(((rgba >> 8) & 0xFF) * k);
    return (r << 24) | (g << 16) | (b << 8) | (rgba & 0xFF);
}

static void quad(f32 ax, f32 ay, f32 az, f32 bx, f32 by, f32 bz,
                 f32 cx, f32 cy, f32 cz, f32 dx, f32 dy, f32 dz, u32 col)
{
    GX_Position3f32(ax, ay, az); GX_Color1u32(col);
    GX_Position3f32(bx, by, bz); GX_Color1u32(col);
    GX_Position3f32(cx, cy, cz); GX_Color1u32(col);
    GX_Position3f32(dx, dy, dz); GX_Color1u32(col);
}

/* Unit cube with one shade per pair of faces, so it reads as 3D without lights. */
static void draw_shaded_cube(u32 base)
{
    const u32 c0 = base, c1 = shade(base, 0.75f), c2 = shade(base, 0.5f);

    GX_Begin(GX_QUADS, GX_VTXFMT0, 24);
    quad(-1, 1,-1, -1,-1,-1,  1,-1,-1,  1, 1,-1, c0); /* back   */
    quad(-1, 1, 1, -1,-1, 1,  1,-1, 1,  1, 1, 1, c0); /* front  */
    quad(-1, 1, 1,  1, 1, 1,  1, 1,-1, -1, 1,-1, c1); /* top    */
    quad(-1,-1, 1,  1,-1, 1,  1,-1,-1, -1,-1,-1, c1); /* bottom */
    quad(-1, 1, 1, -1, 1,-1, -1,-1,-1, -1,-1, 1, c2); /* left   */
    quad( 1, 1, 1,  1, 1,-1,  1,-1,-1,  1,-1, 1, c2); /* right  */
    GX_End();
}

static void print_centred(GRRLIB_texImg *font, int y, u32 col, const char *text)
{
    int len = 0;
    while (text[len] != '\0') len++;
    GRRLIB_Printf((SCREEN_W - 16 * len) / 2, y, font, col, 1, "%s", text);
}

int main(void)
{
    f32 angle = 0.0f;
    unsigned colour = 0;

    GRRLIB_Init();
    WPAD_Init();
    WPAD_SetDataFormat(WPAD_CHAN_0, WPAD_FMT_BTNS_ACC);

    GRRLIB_texImg *font = GRRLIB_LoadTexture(font_png);
    GRRLIB_InitTileSet(font, 16, 16, 32);

    GRRLIB_Settings.antialias = true;
    GRRLIB_SetBackgroundColour(0x87, 0xCE, 0xEB, 0xFF); /* sky blue */
    GRRLIB_Camera3dSettings(0.0f, 2.0f, 9.0f, 0, 1, 0, 0, 0, 0);

    while (1) {
        WPAD_ScanPads();
        const u32 down = WPAD_ButtonsDown(WPAD_CHAN_0);
        const u32 held = WPAD_ButtonsHeld(WPAD_CHAN_0);

        if (down & WPAD_BUTTON_HOME) break;
        if (down & WPAD_BUTTON_A) colour = (colour + 1) % CUBE_COLOUR_COUNT;

        u32 type = 0;
        const bool remote_ok = WPAD_Probe(WPAD_CHAN_0, &type) == WPAD_ERR_NONE;
        const bool nunchuk_ok = remote_ok && type == WPAD_EXP_NUNCHUK;

        const bool peck = (held & WPAD_BUTTON_B) != 0;
        const bool spin = nunchuk_ok && (held & WPAD_NUNCHUK_BUTTON_Z) != 0;
        angle += spin ? 4.0f : 0.8f;

        /* 3D: the cube */
        GRRLIB_3dMode(0.1f, 1000.0f, 45.0f, false, false);
        GRRLIB_ObjectView(0.0f, peck ? -1.0f : 0.0f, 0.0f,
                          20.0f, angle, 0.0f, 1.5f, 1.5f, 1.5f);
        draw_shaded_cube(CUBE_COLOURS[colour]);

        /* 2D: status text */
        GRRLIB_2dMode();
        print_centred(font, 24, 0x000000FF, "PIGEON-WII  PHASE 0");
        GRRLIB_Printf(40, 360, font, remote_ok ? 0x006400FF : 0xB00000FF, 1,
                      "WII REMOTE: %s", remote_ok ? "CONNECTED" : "NOT FOUND");
        GRRLIB_Printf(40, 380, font, nunchuk_ok ? 0x006400FF : 0xB00000FF, 1,
                      "NUNCHUK:    %s", nunchuk_ok ? "CONNECTED" : "NOT FOUND");
        GRRLIB_Printf(40, 400, font, 0x000000FF, 1, "HELD: %s%s%s",
                      (held & WPAD_BUTTON_A) ? "A " : "",
                      peck ? "B " : "",
                      spin ? "Z " : "");
        print_centred(font, 440, 0x000000FF, "A COLOUR  B PECK  Z SPIN  HOME EXIT");

        GRRLIB_Render();
    }

    GRRLIB_FreeTexture(font);
    GRRLIB_Exit();
    return 0;
}
