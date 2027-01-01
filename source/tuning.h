/*
 * tuning.h - every threshold and constant of the game, in one place (N-5).
 * Starting values; they are adjusted after Ahmed's tests.
 */
#ifndef TUNING_H
#define TUNING_H

#define MAX_PLAYERS             4
#define FRAMES_PER_SECOND       60

/* --- input --- */
/* Good frames in a row before the game resumes after a reconnection. Button
 * presses are also ignored this long after a Wii Remote connects, because
 * 1+2 is how the player connects it. */
#define INPUT_READY_FRAMES      30

/* --- flap detection, from Ahmed's recordings in tests/data --- */
#define FLAP_SMOOTHING          0.35f   /* 1 = no smoothing */
#define FLAP_THRESHOLD          1.0f    /* g above gravity that starts a flap */
#define FLAP_RISE               0.6f    /* and g above the last valley */
#define FLAP_END_RATIO          0.6f    /* a flap ends at this part of its peak */
#define FLAP_REST_FRAMES        18      /* ignores the hand coming back up */
#define FLAP_REF_REMOTE         0.80f   /* g*s of a normal flap, per hand: */
#define FLAP_REF_NUNCHUK        0.50f   /* makes both wings equal (F-4) */

/* --- tilt (F-5) --- */
#define DEGREES_PER_RADIAN      57.29578f
#define TILT_CALM_G             0.15f   /* readable this close to 1 g */
#define TILT_CALM_FRAMES        6       /* and after this many calm frames */
#define TILT_SMOOTHING          0.25f

/* --- editing thresholds on the calibration screen (F-21) --- */
#define EDIT_REPEAT_DELAY       24      /* frames held before it repeats */
#define EDIT_REPEAT_EVERY       4
#define EDIT_THRESHOLD_STEP     0.1f
#define EDIT_THRESHOLD_MIN      0.3f
#define EDIT_THRESHOLD_MAX      8.0f    /* above any real flap: turns it off */
#define EDIT_REF_STEP           0.05f
#define EDIT_REF_MIN            0.1f
#define EDIT_REF_MAX            3.0f
#define EDIT_REST_MIN           3
#define EDIT_REST_MAX           60

/* --- recording --- */
#define REC_COUNTDOWN_FRAMES    (3 * FRAMES_PER_SECOND)
#define REC_MAX_FRAMES          (15 * FRAMES_PER_SECOND)
#define REC_MAX_FILES           99      /* per kind: RIGHT-01 .. RIGHT-99 */
#define REC_PATH_SIZE           64
#define REC_LINE_SIZE           128

/* --- screen --- */
#define SCREEN_W                640
#define SCREEN_H                480
#define FONT_W                  16
#define FONT_H                  16
#define FONT_FIRST_CHAR         32
#define FPS_WINDOW_FRAMES       30      /* frames averaged by the counter */

#define UI_MARGIN               32
#define UI_LINE                 20
#define UI_TEXT_SIZE            40      /* one full line of text + 0 */
#define UI_FPS_X                496
#define UI_LINE_THICKNESS       3
#define UI_WING_BODY            12      /* half the gap between the wings */
#define UI_WING_SPAN            130
#define UI_WING_RISE            24      /* pixels up or down at full tilt */
#define UI_WING_FULL_TILT       45.0f   /* degrees */

/* rows of the calibration screen, in UI_LINE steps */
#define UI_ROW_TITLE            0
#define UI_ROW_REMOTE           1
#define UI_ROW_NUNCHUK          5
#define UI_ROW_WINGS            9
#define UI_ROW_EDIT             11
#define UI_ROW_REC_STATE        17
#define UI_ROW_BUTTONS          18
#define UI_ROW_HELP             18
#define UI_ROW_HELP2            19

/* rows of the play screen */
#define UI_ROW_PLAY_COUNT       6
#define UI_ROW_PLAY_STATE       9
#define UI_ROW_PLAY_LOST        11

/* colours, 0xRRGGBBAA */
#define COL_BACKGROUND_R        0x10
#define COL_BACKGROUND_G        0x18
#define COL_BACKGROUND_B        0x28
#define COL_TEXT                0xFFFFFFFFu
#define COL_DIM                 0x90A0B8FFu
#define COL_GOOD                0x70E080FFu
#define COL_BAD                 0xFF7060FFu
#define COL_WARN                0xFFD050FFu

#endif
