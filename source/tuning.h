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

#define STICK_DEAD_ZONE         0.2f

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

/* --- landing, walking and take-off (F-11, F-16) --- */
#define LAND_HEIGHT             2.0f    /* Z lands below this, metres */
#define LAND_GIVE_UP            3.0f    /* slid off a box: glides again */
#define LAND_SINK_MAX           2.0f    /* m/s, slower close to the floor: */
#define LAND_SINK_MIN           0.4f
#define LAND_SINK_PER_METRE     1.5f
#define LAND_RATE               6.0f
#define LAND_BRAKE              2.5f
#define TAKEOFF_PAIR_FRAMES     9       /* both wings begin within 150 ms */
#define WALK_SPEED              2.0f
#define WALK_BACK               0.5f    /* part of it, backwards */
#define WALK_RATE               8.0f
#define WALK_TURN               120.0f
#define STEP_LENGTH             0.35f
#define PIGEON_RADIUS           0.3f
#define WALL_SLOWS              0.1f    /* part of the lost speed, per frame */
#define LEDGE                   0.02f

/* --- beak and legs (F-12, F-14, F-15) --- */
#define PECK_FRAMES             18      /* 300 ms: longer carries */
#define PECK_MIN_FRAMES         9       /* the head stays down, to be seen */
#define PECK_SMOOTHING          0.35f
#define BEAK_AHEAD              0.8f
#define BEAK_HEIGHT             0.82f
#define BEAK_REACH              0.6f
#define TWIG_REACH              1.0f    /* it is long, so easier */
#define ITEM_LEVEL              0.3f    /* same floor as the pigeon */
#define GRAB_REACH              1.5f
#define GRAB_HEIGHT             2.0f
#define GRAB_SEE_HEIGHT         3.0f    /* and no farther above it */
#define GRAB_AHEAD              6.0f    /* Z means grab with a twig this close */
#define GRAB_CLEAR              0.5f
#define FEET_ITEM_HEIGHT        (-0.05f)
#define GRAIN_BACK_FRAMES       3600
#define GRAVITY                 9.8f

/* --- world (F-10) --- */
#define WORLD_CEILING           50.0f
#define WORLD_CEILING_FADE      5.0f
#define WORLD_HALF_SIZE         300.0f
#define WORLD_EDGE              20.0f   /* turns home this close to the edge */
#define EDGE_HOME_ANGLE         45.0f
#define EDGE_TURN_RATE          90.0f

#define START_CLEAR_RADIUS      15.0f   /* no boxes around the start */
#define GRAIN_WIDTH             0.16f
#define GRAIN_HEIGHT            0.08f
#define TWIG_LENGTH             1.0f
#define TWIG_THICKNESS          0.06f
#define BRANCH_TURN             50.0f   /* the small branch of a twig */
#define BRANCH_LENGTH           0.4f    /* parts of the twig */
#define BRANCH_THICKNESS        0.8f

/* --- camera (F-17); how much of the gap is closed per second --- */
#define CAMERA_FOLLOW           8.0f
#define CAMERA_FOLLOW_HEIGHT    4.0f
#define CAMERA_FOLLOW_TURN      3.0f
#define VIEW_DISTANCE           6.0f
#define VIEW_HEIGHT             2.2f
#define VIEW_LOWEST             0.3f    /* above the pigeon's feet */
#define VIEW_CHECKS             24      /* points looked at for boxes */
#define VIEW_BOX_MARGIN         0.2f
#define VIEW_REACH_MIN          0.05f
#define VIEW_CLIMB              2.0f
#define LOOK_AROUND_MAX         150.0f  /* degrees, by the stick */
#define LOOK_ABOVE_MAX          50.0f
#define LOOK_BELOW_MAX          18.0f
#define LOOK_FOLLOW             5.0f
#define LOOK_RETURN             3.0f
#define VIEW_NEAR               0.3f
#define VIEW_FAR                900.0f
#define VIEW_FOV                50.0f
#define ASPECT_NORMAL           (4.0f / 3.0f)
#define ASPECT_WIDE             (16.0f / 9.0f)

/* --- scene (F-18) --- */
#define FOG_START               120.0f
#define FOG_END                 350.0f
#define GRID_STEP               10.0f
#define GRID_LINE_WIDTH         12      /* in sixths of a pixel */
#define BOX_STRIPE              5.0f    /* metres */
#define BOX_STRIPE_SHADE        0.88f
#define BOX_COLOUR_8            5.0f    /* from this height, metres */
#define BOX_COLOUR_15           10.0f
#define BOX_COLOUR_25           20.0f
#define BOX_COLOUR_40           30.0f
#define SMALL_OBJECT_RANGE      90.0f   /* grains farther away are not drawn */
#define SUN_X                   30.0f   /* from the pigeon */
#define SUN_Y                   100.0f
#define SUN_Z                   60.0f
#define SUN_REACH               1000.0f

/* --- the drawn pigeon (F-19), metres; the round parts are in
 * render_pigeon.c --- */
#define BODY_HEIGHT             0.47f   /* middle of the body above the feet */
#define WING_ROOT_X             0.18f
#define WING_ROOT_Y             0.10f
#define WING_ROOT_Z             (-0.28f)
#define WING_INNER              0.55f
#define WING_OUTER              0.65f
#define WING_CHORD              0.55f   /* front to back */
#define WING_CHORD_ELBOW        0.48f
#define WING_CHORD_TIP          0.14f
#define WING_TIP_SWEEP          18.0f   /* degrees */
#define WING_BAR_START          0.62f   /* the dark bar, part of the chord */
#define WING_BAR_END            0.76f
#define WING_TIP_FOLLOW         0.25f
#define WING_FOLD_DIVE          50.0f   /* degrees swept back */
#define WING_TUCK_AFTER         40      /* calm frames on the ground */
#define WING_TUCKED             0.6f    /* drawn closed above this */
#define LEG_SWING               32.0f   /* degrees */
#define LEG_BACK                50.0f   /* with a twig in the air */
#define HEAD_BOB                0.06f
#define PECK_BODY               30.0f   /* degrees forward */
#define PECK_NECK               45.0f
#define WING_FOLD_FOLLOW        0.10f
#define TAIL_START              0.40f
#define TAIL_LENGTH             0.45f
#define TAIL_ROOT_HALF          0.10f
#define TAIL_HALF               0.15f
#define TAIL_FAN                0.14f
#define BEAK_RADIUS             0.045f
#define BEAK_LENGTH             0.16f
#define LEG_X                   0.11f
#define LEG_TOP                 0.19f
#define LEG_LENGTH              0.27f
#define LEG_RADIUS              0.025f
#define LEG_SIDES               8
#define FOOT_WIDTH              0.10f
#define FOOT_LENGTH             0.20f
#define SHADOW_RADIUS           0.45f
#define SHADOW_SIDES            14
#define SHADOW_LIFT             0.01f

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

/* --- the lesson, and learning a player's strength --- */
#define LEARN_FLAPS             5       /* for each hand */
#define LEARN_THRESHOLD         0.5f    /* g, while learning */
#define LEARN_FIRMNESS          1.2f    /* people flap harder than usual here */
#define LEARN_THRESHOLD_MIN     0.5f
#define LEARN_THRESHOLD_MAX     1.2f
#define LESSON_CALM_FRAMES      60
#define LESSON_HEIGHT           10.0f
#define LESSON_GLIDE_FRAMES     180
#define LESSON_GRAINS           5
#define LESSON_DONE_FRAMES      480     /* WELL DONE stays this long */

/* --- sound --- */
#define SOUND_RATE              32000   /* samples per second */
#define SOUND_WIND_MS           3000    /* then it repeats */
#define SOUND_FLAP_MS           230
#define SOUND_PECK_MS           60
#define SOUND_EAT_MS            260
#define SOUND_COO_MS            1300
#define SOUND_LAND_MS           160
#define VOLUME_FLAP_MIN         0.25f
#define VOLUME_FLAP_MAX         0.9f
#define VOLUME_FAR_SIDE         0.35f   /* in the other speaker */
#define VOLUME_WIND             0.6f    /* at the speed of a dive */
#define VOLUME_PECK             0.5f
#define VOLUME_EAT              0.5f
#define VOLUME_COO              0.45f
#define VOLUME_LAND             0.6f
#define COO_AFTER_FRAMES        240     /* standing quietly */
#define COO_EVERY_FRAMES        600
#define COO_SPEED               0.1f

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
#define UI_MODE_X               272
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

/* the play screen: boxes, by their middle */
#define UI_ROW_PLAY_FPS         3
#define UI_TOP_Y                52      /* height, speed, grains */
#define UI_TOP_W                184
#define UI_TOP_STEP             196
#define UI_HELP_Y               388

/* words, in pixels of a full 4:3 screen */
#define WORDS_PITCH             36      /* from line to line */
#define WORDS_GAP               9       /* around a number */
#define BOX_PAD_X               14
#define BOX_PAD_Y               3
#define BOX_LINE                3
#define BUBBLE_PAD_X            26
#define BUBBLE_PAD_Y            12
#define BUBBLE_ROUND            30
#define BUBBLE_LINE             4
#define BUBBLE_TAIL_HALF        17      /* of its width at the bubble */
#define BUBBLE_TAIL_LINE        6
#define BUBBLE_TAIL_INSIDE      0.22f   /* how far the white stays from the tip */
#define BUBBLE_TAIL_ASIDE       34      /* it leans, like in a comic */
#define BUBBLE_TAIL_BELOW       46      /* the tip, under the pigeon */
#define BUBBLE_TAIL_SHORTEST    18
#define BUBBLE_TAIL_LONGEST     70

/* colours, 0xRRGGBBAA */
#define COL_MENU                0x101828FFu
#define COL_SKY                 0x3C78B4FFu
#define COL_GROUND              0x3C7A3CFFu
#define COL_GRID                0x6FAF60FFu
#define COL_SHADOW              0x204020FFu
#define COL_BODY                0xA4ACBCFFu
#define COL_NECK                0x2E8060FFu
#define COL_HEAD                0x6C7890FFu
#define COL_BEAK                0xF09040FFu
#define COL_EYE                 0x201008FFu
#define COL_WING                0xB8C0CCFFu
#define COL_WING_TIP            0x8C94A4FFu
#define COL_FEATHER_BAR         0x383C48FFu
#define COL_AMBIENT             0x808488FFu
#define COL_SUN                 0xFFFFF0FFu
#define COL_BOX_3               0xE8D060FFu     /* by height in metres */
#define COL_BOX_8               0xE89848FFu
#define COL_BOX_15              0xD06058FFu
#define COL_BOX_25              0xA070C0FFu
#define COL_BOX_40              0xE8E8F0FFu
#define COL_GRAIN               0xFFE060FFu
#define COL_TWIG                0x7A4A24FFu
#define COL_INK                 0x181820FFu
#define COL_PAPER               0xFFFFFFFFu
#define COL_BOX                 0xFFF2B8FFu
#define COL_TEXT                0xFFFFFFFFu
#define COL_DIM                 0x90A0B8FFu
#define COL_GOOD                0x70E080FFu
#define COL_BAD                 0xFF7060FFu
#define COL_WARN                0xFFD050FFu

#endif
