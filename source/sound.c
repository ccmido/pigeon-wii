#include "sound.h"
#include "synth.h"
#include "tuning.h"

#include <asndlib.h>
#include <gccore.h>
#include <math.h>

/* Voice 0 is the wind, then two for the wings of each player; the other
 * sounds take the rest in turn. */
#define VOICE_WIND   0
#define VOICE_WINGS  1
#define VOICE_OTHERS (VOICE_WINGS + 2 * MAX_PLAYERS)

static s16  samples[SYNTH_TOTAL] ATTRIBUTE_ALIGN(32);
static s16 *start_of[SOUND_COUNT];
static int  next_voice = VOICE_OTHERS;
static bool on;

static s32 level(float volume)
{
    return (s32)(MAX_VOLUME * fmaxf(0.0f, fminf(1.0f, volume)));
}

static void play_on(int voice, sound_t s, s32 left, s32 right)
{
    ASND_SetVoice(voice, VOICE_MONO_16BIT, SOUND_RATE, 0, start_of[s],
                  synth_length(s) * (s32)sizeof(s16), left, right, NULL);
}

void sound_init(void)
{
    s16 *at = samples;

    for (int s = 0; s < SOUND_COUNT; s++) {
        start_of[s] = at;
        synth_make((sound_t)s, at);
        at += synth_length((sound_t)s);
    }
    DCFlushRange(samples, sizeof samples);
    ASND_Init();
    ASND_SetInfiniteVoice(VOICE_WIND, VOICE_MONO_16BIT, SOUND_RATE, 0,
                          start_of[SOUND_WIND],
                          synth_length(SOUND_WIND) * (s32)sizeof(s16), 0, 0);
    on = true;
    ASND_Pause(0);
}

void sound_play(sound_t s, float volume)
{
    if (!on) return;
    play_on(next_voice, s, level(volume), level(volume));
    if (++next_voice == MAX_SND_VOICES) next_voice = VOICE_OTHERS;
}

void sound_flap(int player, bool right, float strength, bool begins)
{
    const int voice = VOICE_WINGS + 2 * player + (right ? 1 : 0);
    const float v = VOLUME_FLAP_MIN + (VOLUME_FLAP_MAX - VOLUME_FLAP_MIN)
                                      * strength / FLAP_STRENGTH_MAX;
    const s32 near = level(v), far = level(v * VOLUME_FAR_SIDE);

    if (!on) return;
    if (begins)
        play_on(voice, SOUND_FLAP, right ? far : near, right ? near : far);
    else
        ASND_ChangeVolumeVoice(voice, right ? far : near, right ? near : far);
}

void sound_wind(float volume)
{
    ASND_ChangeVolumeVoice(VOICE_WIND, level(volume), level(volume));
}

void sound_toggle(void)
{
    on = !on;
    ASND_Pause(!on);
}

bool sound_is_on(void) { return on; }

void sound_exit(void) { ASND_End(); }
