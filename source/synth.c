/*
 * The shapes of the sounds: their pitches and mixes are kept here, like the
 * round parts of the pigeon in render_pigeon.c.
 */
#include "synth.h"

#include <math.h>

#define TWO_PI  6.2831853f
#define FULL    30000.0f

static uint32_t seed;

static float noise(void)                 /* -1 to 1 */
{
    seed = seed * 1664525u + 1013904223u;
    return (float)(seed >> 16) / 32768.0f - 1.0f;
}

int synth_length(sound_t s)
{
    static const int LENGTH[SOUND_COUNT] = {
        [SOUND_WIND] = SYNTH_SAMPLES(SOUND_WIND_MS),
        [SOUND_FLAP] = SYNTH_SAMPLES(SOUND_FLAP_MS),
        [SOUND_PECK] = SYNTH_SAMPLES(SOUND_PECK_MS),
        [SOUND_EAT]  = SYNTH_SAMPLES(SOUND_EAT_MS),
        [SOUND_COO]  = SYNTH_SAMPLES(SOUND_COO_MS),
        [SOUND_LAND] = SYNTH_SAMPLES(SOUND_LAND_MS),
    };
    return LENGTH[s];
}

static void put(int16_t *out, float v)
{
    *out = (int16_t)(FULL * fmaxf(-1.0f, fminf(1.0f, v)));
}

/* Rises and falls smoothly between two moments, 0 outside them. */
static float swell(float t, float from, float to)
{
    if (t <= from || t >= to) return 0.0f;
    return sinf((t - from) / (to - from) * TWO_PI * 0.5f);
}

/* Soft noise. The end is blended into the start, so that it can repeat. */
static void make_wind(int16_t *out, int n)
{
    const int blend = n / 4;
    float low = 0.0f, lower = 0.0f;

    for (int i = -blend; i < n; i++) {
        low += 0.06f * (noise() - low);
        lower += 0.06f * (low - lower);
        const float v = lower * 3.2f;
        if (i < 0) {                     /* kept for the end */
            put(&out[n + i], v * (float)(i + blend) / blend);
        } else if (i < n - blend) {
            put(&out[i], v);
        } else {
            const float k = (float)(n - i) / blend;
            put(&out[i], v * k + out[i] / FULL);
        }
    }
}

void synth_make(sound_t s, int16_t *out)
{
    const int n = synth_length(s);
    float low = 0.0f, phase = 0.0f;

    seed = 12345u + (uint32_t)s;
    if (s == SOUND_WIND) {
        make_wind(out, n);
        return;
    }
    for (int i = 0; i < n; i++) {
        const float t = (float)i / n;                /* 0 to 1 */
        const float ease = fminf(1.0f, (float)(n - i) / 64.0f);  /* no click */
        float hz = 0.0f, v = 0.0f;

        switch (s) {
        case SOUND_FLAP:                 /* air, duller towards the end */
            low += (0.30f - 0.22f * t) * (noise() - low);
            v = low * 1.4f * swell(powf(t, 0.6f), 0.0f, 1.0f);
            break;
        case SOUND_PECK:
            hz = 900.0f - 500.0f * t;
            v = (0.6f * sinf(phase) + 0.3f * noise()) * expf(-7.0f * t);
            break;
        case SOUND_EAT:                  /* two rising notes */
            hz = t < 0.4f ? 880.0f : 1320.0f;
            v = 0.5f * sinf(phase) * (t < 0.4f ? swell(t, 0.0f, 0.42f)
                                               : expf(-5.0f * (t - 0.4f)));
            break;
        case SOUND_COO: {                /* coo, COOO, coo */
            const float a = swell(t, 0.00f, 0.22f);
            const float b = swell(t, 0.24f, 0.72f);
            const float c = swell(t, 0.76f, 1.00f);
            hz = 290.0f + 70.0f * b + 20.0f * a
                 + 9.0f * sinf(TWO_PI * 24.0f * t);  /* the throat trembles */
            v = (0.55f * a + 0.8f * b + 0.5f * c)
                * (0.8f * sinf(phase) + 0.15f * sinf(2.0f * phase));
            break;
        }
        case SOUND_LAND:
            hz = 130.0f - 60.0f * t;
            low += 0.15f * (noise() - low);
            v = (0.7f * sinf(phase) + 0.5f * low) * expf(-6.0f * t);
            break;
        default:
            break;
        }
        phase = fmodf(phase + TWO_PI * hz / SOUND_RATE, TWO_PI);
        put(&out[i], v * ease);
    }
}
