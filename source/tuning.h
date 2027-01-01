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
#define UI_VALUE_X              224     /* status text and bars start here */
#define UI_FPS_X                496
#define UI_BAR_W                384
#define UI_BAR_H                12
#define UI_BAR_MARK_W           6
#define DEBUG_BAR_RANGE_G       4.0f    /* bars go from -4 g to +4 g */

/* rows of the calibration screen, in UI_LINE steps */
#define UI_ROW_TITLE            0
#define UI_ROW_REMOTE           2
#define UI_ROW_NUNCHUK          7
#define UI_ROW_BUTTONS          12
#define UI_ROW_FLAPS            13
#define UI_ROW_REC              15
#define UI_ROW_REC_STATE        16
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
#define COL_BAR_BACK            0x304058FFu
#define COL_BAR_ZERO            0x90A0B8FFu

#endif
