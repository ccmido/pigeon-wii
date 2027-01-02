/*
 * The calculated sounds: loud enough, never clipped, no click at the ends.
 * How they sound to the ear needs Ahmed. Also writes them to out/ as WAV.
 */
#include "synth.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int checks, failures;
#define CHECK(c) do { checks++; if (!(c)) { failures++; \
    printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void put(FILE *f, uint32_t v, int bytes)
{
    while (bytes-- > 0) { fputc((int)(v & 255), f); v >>= 8; }
}

static void save(const char *name, const int16_t *s, int n)
{
    char path[64];
    snprintf(path, sizeof path, "out/%s.wav", name);
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fputs("RIFF", f); put(f, 36 + n * 2, 4); fputs("WAVEfmt ", f);
    put(f, 16, 4); put(f, 1, 2); put(f, 1, 2); put(f, SOUND_RATE, 4);
    put(f, SOUND_RATE * 2, 4); put(f, 2, 2); put(f, 16, 2);
    fputs("data", f); put(f, n * 2, 4);
    for (int i = 0; i < n; i++) put(f, (uint16_t)s[i], 2);
    fclose(f);
}

int main(void)
{
    static const char *const NAMES[SOUND_COUNT] = { "wind", "flap", "peck",
                                                    "eat", "coo", "land" };
    static int16_t s[SYNTH_TOTAL + 16];
    int total = 0;

    for (int k = 0; k < SOUND_COUNT; k++) {
        const int n = synth_length((sound_t)k);
        int peak = 0, clipped = 0, jump = 0;
        double sum = 0;

        total += n;
        CHECK(n > 0 && n % 16 == 0);
        for (int i = 0; i < n + 16; i++) s[i] = 31111;
        synth_make((sound_t)k, s);
        for (int i = n; i < n + 16; i++) CHECK(s[i] == 31111);
        for (int i = 0; i < n; i++) {
            const int v = abs(s[i]);
            if (v > peak) peak = v;
            if (v >= 30000) clipped++;
            if (i > 0 && abs(s[i] - s[i - 1]) > jump) jump = abs(s[i] - s[i - 1]);
            sum += (double)s[i] * s[i];
        }
        printf("%-5s %4d ms  peak %5d  rms %5.0f  clipped %d\n", NAMES[k],
               n * 1000 / SOUND_RATE, peak, sqrt(sum / n), clipped);
        CHECK(peak > 6000 && clipped == 0);
        if (k == SOUND_WIND)
            CHECK(abs(s[0] - s[n - 1]) <= jump);     /* repeats smoothly */
        else
            CHECK(abs(s[n - 1]) < 600);
        save(NAMES[k], s, n);
    }
    CHECK(total == SYNTH_TOTAL);
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
