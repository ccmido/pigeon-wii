/*
 * render.h - all drawing. Everything is placed inside a screen region, so
 * that split screen can be added later (N-4).
 */
#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>

#include "camera.h"
#include "ground.h"
#include "pigeon.h"
#include "words.h"

typedef struct { int x, y, w, h; } region_t;         /* one per player */

typedef struct {
    float right, left;                   /* drawn angle, degrees */
    float right_tip, left_tip;           /* the outer half, a little later */
    float fold;                          /* degrees swept back, in a dive */
    float fan;                           /* tail, 0 to 1 */
    float tuck;                          /* wings closed on the ground, 0 to 1 */
    int   calm_frames;
} wing_pose_t;                           /* one per player */

void     render_init(void);
void     render_text(const region_t *r, int x, int y, uint32_t rgba,
                     const char *text);
void     render_line(const region_t *r, float x0, float y0, float x1, float y1,
                     uint32_t rgba);
/* In words, like a comic. numbers fills the gaps of the message, or is NULL.
 * The pigeon speaks at the bottom of its region; a box is placed by its middle
 * in parts of a full screen, and grows when w is too small. */
void     render_say(const region_t *r, const pigeon_t *who, words_t what,
                    const int *numbers);
void     render_box(const region_t *r, int x, int y, int w, words_t what,
                    const int *numbers);
/* For each player: the world, then pigeons, then the end, then any text. */
void     render_world(const region_t *r, const camera_t *c);
void     render_pigeon(const pigeon_t *p, const actions_t *a,
                       const wing_pose_t *w);
void     render_world_end(void);
/* right and left are the angles from flap_pose. Once per frame. */
void     wing_pose_update(wing_pose_t *w, float right, float left,
                          const pigeon_t *p);
void     render_background(uint32_t rgba);            /* from the next frame */
void     render_end_frame(void);         /* shows the frame, waits for vsync */
uint32_t render_frame(void);             /* display frame number; jumps when
                                            a frame is missed */
float    render_fps(void);
float    render_fps_lowest(void);        /* since render_fps_restart */
void     render_fps_restart(void);
void     render_exit(void);

#endif
