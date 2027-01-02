/*
 * sound.h - playing the sounds. They are calculated by synth.c at the start,
 * so there is no file to load (N-7).
 */
#ifndef SOUND_H
#define SOUND_H

#include <stdbool.h>

typedef enum { SOUND_WIND, SOUND_FLAP, SOUND_PECK, SOUND_EAT, SOUND_COO,
               SOUND_LAND, SOUND_COUNT } sound_t;

void sound_init(void);
void sound_play(sound_t s, float volume);            /* 0 to 1 */
/* Every frame of a stroke, so that it is heard as soon as the arm moves and
 * grows with the strength so far. The right wing is in the right speaker. */
void sound_flap(int player, bool right, float strength, bool begins);
void sound_wind(float volume);           /* once per frame */
void sound_toggle(void);
bool sound_is_on(void);
void sound_exit(void);

#endif
