/*
 * input.h - Wii Remote (right wing) and Nunchuk (left wing), per player.
 * No libogc types here, so the PC tests can use it. F-1, F-2.
 */
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stdint.h>

typedef struct { float x, y, z; } gvec_t;            /* in g */
typedef struct { float x, y; } stick_t;  /* -1 to 1, right and up positive */

/* These values are also the "buttons" column of the recordings: do not
 * renumber them. */
enum {
    BTN_A     = 1 << 0,  BTN_B     = 1 << 1,
    BTN_1     = 1 << 2,  BTN_2     = 1 << 3,
    BTN_PLUS  = 1 << 4,  BTN_MINUS = 1 << 5,
    BTN_HOME  = 1 << 6,
    BTN_UP    = 1 << 7,  BTN_DOWN  = 1 << 8,
    BTN_LEFT  = 1 << 9,  BTN_RIGHT = 1 << 10,
    BTN_Z     = 1 << 11, BTN_C     = 1 << 12
};

/* What the hardware says in one frame. */
typedef struct {
    bool     remote_ok, nunchuk_ok;
    gvec_t   remote_g, nunchuk_g;
    stick_t  stick;                      /* of the Nunchuk */
    uint32_t held;                       /* BTN_* bits */
} input_raw_t;

typedef struct {
    gvec_t   remote_g, nunchuk_g;        /* zero while disconnected */
    stick_t  stick;                      /* zero near the middle too */
    uint32_t held, down, up;             /* BTN_* bits */
    bool     remote_ok, nunchuk_ok;      /* this frame */
    uint16_t remote_frames;              /* frames since the remote came */
    uint16_t stable_frames;              /* frames in a row with both ok */
    bool     ready;                      /* false at once on loss, true after
                                            INPUT_READY_FRAMES good frames */
} input_t;

void input_init(void);
void input_scan(void);                   /* once per frame, all channels */
void input_read(int chan, input_t *in);  /* once per frame per player */

/* Pure logic behind input_read: edges, connection state. */
void input_update(input_t *in, const input_raw_t *raw);

#endif
