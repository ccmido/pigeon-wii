/*
 * player.h - everything that belongs to one player (N-4).
 */
#ifndef PLAYER_H
#define PLAYER_H

#include "camera.h"
#include "flap.h"
#include "ground.h"
#include "input.h"
#include "lesson.h"
#include "pigeon.h"
#include "render.h"

typedef struct {
    bool stroke_right, stroke_left;      /* in the frame before */
    bool in_air;
    int  grains;
    int  quiet_frames;                   /* standing still */
} heard_t;                               /* what the sounds follow */

typedef struct {
    int      chan;
    bool     active;
    input_t  in;
    flap_t   right, left;                /* Wii Remote, Nunchuk */
    wings_t  wings;                      /* what the hands did this frame */
    pigeon_t pigeon;
    actions_t actions;
    camera_t camera;
    wing_pose_t pose;                    /* for drawing only */
    lesson_t lesson;
    heard_t  heard;
    region_t region;
} player_t;

#endif
