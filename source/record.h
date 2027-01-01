/*
 * record.h - records real flaps to CSV files on the SD card, for phase 2.
 * One recording at a time. Samples stay in a fixed buffer in memory; the SD
 * card is only touched by record_init and record_save.
 */
#ifndef RECORD_H
#define RECORD_H

#include <stddef.h>

#include "input.h"

typedef enum { REC_RIGHT, REC_LEFT, REC_BOTH, REC_STRONG,
               REC_SLOW, REC_STILL, REC_KIND_COUNT } rec_kind_t;
typedef enum { REC_IDLE, REC_COUNTDOWN, REC_RUNNING, REC_SAVE_PENDING,
               REC_SAVED, REC_CANCELLED, REC_NO_SD, REC_ERROR } rec_state_t;

typedef struct {
    uint32_t frame;                      /* display frames since the start */
    gvec_t   remote_g, nunchuk_g;
    uint32_t buttons;
} rec_sample_t;

bool        record_init(void);           /* mounts the SD card once */
void        record_start(rec_kind_t kind);
void        record_stop(void);           /* keep what we have and save it */
void        record_cancel(void);         /* throw it away */
/* Once per frame. Cancels by itself if a controller is lost. */
void        record_update(const input_t *in, uint32_t frame);
bool        record_save(void);           /* blocking SD write */
rec_state_t record_state(void);
bool        record_busy(void);           /* countdown or running */
int         record_frames_left(void);
const char *record_kind_name(rec_kind_t kind);
const char *record_last_file(void);      /* file name of the last save */
int         record_format_line(char *out, size_t size, const rec_sample_t *s);

#endif
