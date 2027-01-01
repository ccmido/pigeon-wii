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

/* --- the drawn wing; 1 = no smoothing --- */
#define POSE_G_SMOOTHING        0.3f
#define POSE_MIN_G              0.2f
#define POSE_DOWN               45.0f   /* degrees at the end of a beat */
#define POSE_UP                 (-30.0f)
#define POSE_DOWN_SMOOTHING     0.3f
#define POSE_SMOOTHING          0.15f
#define POSE_LIMIT              80.0f

/* --- flight (F-6 to F-9); metres, seconds, degrees --- */
#define FLAP_STRENGTH_MAX       1.5f
#define LIFT_PER_FLAP           1.0f    /* m/s per wing at strength 1 */
#define THRUST_PER_FLAP         0.25f
#define FLIGHT_SPEED_MAX        12.0f
#define GLIDE_SINK              0.8f
#define GLIDE_SPEED             7.0f
#define GLIDE_AFTER_FRAMES      60      /* without a flap */
#define CLIMB_DECAY             0.9f    /* part of the gap closed per second */
#define SPEED_DECAY             0.4f
#define DIVE_ENTER_TILT         20.0f
#define DIVE_EXIT_TILT          12.0f
#define DIVE_SINK               7.0f
#define DIVE_SPEED              15.0f
#define DIVE_RATE               2.0f
#define DIVE_SPEED_RATE         1.0f
#define PAIR_FRAMES             9       /* 150 ms: two flaps make a pair */
#define PAIR_DEAD_ZONE          0.35f   /* strength difference that is ignored */
#define TURN_PER_FLAP           18.0f
#define TURN_EASE               4.0f
#define BANK_DEAD_ZONE          10.0f
#define BANK_TURN_RATE          2.0f    /* deg/s for each degree of lean */
#define BANK_TURN_MAX           60.0f
#define GROUND_FRICTION         3.0f
#define POSE_RATE               6.0f
#define BANK_PER_TURN_RATE      0.6f

/* --- world (F-10) --- */
#define WORLD_CEILING           50.0f
#define WORLD_CEILING_FADE      5.0f
#define WORLD_HALF_SIZE         300.0f
#define WORLD_EDGE              20.0f   /* turns home this close to the edge */
#define EDGE_HOME_ANGLE         45.0f
#define EDGE_TURN_RATE          90.0f

/* --- simple view of phase 3 --- */
#define VIEW_NEAR               0.3f
#define VIEW_FAR                900.0f
#define VIEW_FOV                50.0f
#define VIEW_DISTANCE           6.0f
#define VIEW_HEIGHT             2.2f
#define VIEW_TURN_SMOOTHING     0.08f
#define GRID_STEP               10.0f
#define GRID_LINE_WIDTH         12      /* in sixths of a pixel */
#define BODY_HALF               0.35f   /* the cube that stands for the pigeon */
#define WING_LENGTH             1.1f
#define WING_HALF_DEPTH         0.25f
#define SHADE_SIDE              0.75f
#define SHADE_DARK              0.5f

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
#define UI_ROW_PLAY_FLIGHT      1
#define UI_ROW_PLAY_MODE        2
#define UI_ROW_PLAY_STATE       9
#define UI_ROW_PLAY_LOST        11

/* colours, 0xRRGGBBAA */
#define COL_MENU                0x101828FFu
#define COL_SKY                 0x3C78B4FFu
#define COL_GROUND              0x3C7A3CFFu
#define COL_GRID                0x6FAF60FFu
#define COL_SHADOW              0x204020FFu
#define COL_BODY                0xC8CCD4FFu
#define COL_WING                0x8890A0FFu
#define COL_TEXT                0xFFFFFFFFu
#define COL_DIM                 0x90A0B8FFu
#define COL_GOOD                0x70E080FFu
#define COL_BAD                 0xFF7060FFu
#define COL_WARN                0xFFD050FFu

#endif
