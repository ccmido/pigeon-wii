#include "input.h"
#include "tuning.h"

#include <math.h>

static uint16_t count_up(uint16_t n)
{
    return n < INPUT_READY_FRAMES ? (uint16_t)(n + 1) : n;
}

/* Nothing near the middle, then growing smoothly from 0 to 1. */
static stick_t clean_stick(stick_t s)
{
    const float length = sqrtf(s.x * s.x + s.y * s.y);
    float k = 0.0f;

    if (length > STICK_DEAD_ZONE)
        k = fminf(1.0f, (length - STICK_DEAD_ZONE) / (1.0f - STICK_DEAD_ZONE))
            / length;
    s.x *= k;
    s.y *= k;
    return s;
}

void input_update(input_t *in, const input_raw_t *raw)
{
    static const gvec_t zero = { 0.0f, 0.0f, 0.0f };
    static const stick_t middle = { 0.0f, 0.0f };
    const uint32_t before = in->held;
    const uint32_t held = raw->remote_ok ? raw->held : 0;

    in->remote_ok  = raw->remote_ok;
    in->nunchuk_ok = raw->remote_ok && raw->nunchuk_ok;
    in->remote_g   = in->remote_ok ? raw->remote_g : zero;
    in->nunchuk_g  = in->nunchuk_ok ? raw->nunchuk_g : zero;
    in->stick      = clean_stick(in->nunchuk_ok ? raw->stick : middle);

    in->remote_frames = in->remote_ok ? count_up(in->remote_frames) : 0;
    in->stable_frames = in->nunchuk_ok ? count_up(in->stable_frames) : 0;
    in->ready = in->stable_frames >= INPUT_READY_FRAMES;

    in->held = held;
    in->up   = before & ~held;
    in->down = in->remote_frames >= INPUT_READY_FRAMES ? held & ~before : 0;
}

#ifdef GEKKO /* the Wii side; the PC tests feed input_update directly */

#include <stddef.h>
#include <wiiuse/wpad.h>

static const struct { uint32_t wpad, btn; } REMOTE_MAP[] = {
    { WPAD_BUTTON_A,     BTN_A },     { WPAD_BUTTON_B,     BTN_B },
    { WPAD_BUTTON_1,     BTN_1 },     { WPAD_BUTTON_2,     BTN_2 },
    { WPAD_BUTTON_PLUS,  BTN_PLUS },  { WPAD_BUTTON_MINUS, BTN_MINUS },
    { WPAD_BUTTON_HOME,  BTN_HOME },
    { WPAD_BUTTON_UP,    BTN_UP },    { WPAD_BUTTON_DOWN,  BTN_DOWN },
    { WPAD_BUTTON_LEFT,  BTN_LEFT },  { WPAD_BUTTON_RIGHT, BTN_RIGHT },
};

/* A Nunchuk with broken calibration data can give inf or nan. */
static float finite_or_zero(float v)
{
    return isfinite(v) ? v : 0.0f;
}

static gvec_t to_gvec(const gforce_t *g)
{
    const gvec_t v = { finite_or_zero(g->x), finite_or_zero(g->y),
                       finite_or_zero(g->z) };
    return v;
}

void input_init(void)
{
    WPAD_Init();
    WPAD_SetDataFormat(WPAD_CHAN_ALL, WPAD_FMT_BTNS_ACC);
}

void input_scan(void)
{
    WPAD_ScanPads();
}

void input_read(int chan, input_t *in)
{
    input_raw_t raw = { 0 };
    u32 type = WPAD_EXP_NONE;

    raw.remote_ok = WPAD_Probe(chan, &type) == WPAD_ERR_NONE;
    if (raw.remote_ok) {
        const u32 held = WPAD_ButtonsHeld(chan);
        gforce_t g = { 0.0f, 0.0f, 0.0f };

        WPAD_GForce(chan, &g);
        raw.remote_g = to_gvec(&g);
        for (size_t i = 0; i < sizeof(REMOTE_MAP) / sizeof(REMOTE_MAP[0]); i++)
            if (held & REMOTE_MAP[i].wpad) raw.held |= REMOTE_MAP[i].btn;

        if (type == WPAD_EXP_NUNCHUK) {
            expansion_t exp = { 0 };
            WPAD_Expansion(chan, &exp);
            if (exp.type == WPAD_EXP_NUNCHUK) {
                raw.nunchuk_ok = true;
                raw.nunchuk_g = to_gvec(&exp.nunchuk.gforce);
                const float a = exp.nunchuk.js.ang / DEGREES_PER_RADIAN;
                const float m = exp.nunchuk.js.mag;
                raw.stick.x = finite_or_zero(m * sinf(a));
                raw.stick.y = finite_or_zero(m * cosf(a));
                if (held & WPAD_NUNCHUK_BUTTON_Z) raw.held |= BTN_Z;
                if (held & WPAD_NUNCHUK_BUTTON_C) raw.held |= BTN_C;
            }
        }
    }
    input_update(in, &raw);
}

#endif
