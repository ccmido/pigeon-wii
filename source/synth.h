/*
 * synth.h - calculates the sounds. Pure C, so that the PC tests can check
 * them.
 */
#ifndef SYNTH_H
#define SYNTH_H

#include <stdint.h>

#include "sound.h"
#include "tuning.h"

/* Every length is a multiple of 16 samples: the sound chip wants 32 bytes. */
#define SYNTH_SAMPLES(ms)  (SOUND_RATE / 1000 * (ms) / 16 * 16)
#define SYNTH_TOTAL        (SYNTH_SAMPLES(SOUND_WIND_MS) \
                          + SYNTH_SAMPLES(SOUND_FLAP_MS) \
                          + SYNTH_SAMPLES(SOUND_PECK_MS) \
                          + SYNTH_SAMPLES(SOUND_EAT_MS)  \
                          + SYNTH_SAMPLES(SOUND_COO_MS)  \
                          + SYNTH_SAMPLES(SOUND_LAND_MS))

int  synth_length(sound_t s);                        /* samples, one channel */
void synth_make(sound_t s, int16_t *out);            /* fills that many */

#endif
