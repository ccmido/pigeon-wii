/*
 * render.h - all drawing. Everything is placed inside a screen region, so
 * that split screen can be added later (N-4).
 */
#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>

typedef struct { int x, y, w, h; } region_t;         /* one per player */

void     render_init(void);
void     render_text(const region_t *r, int x, int y, uint32_t rgba,
                     const char *text);
void     render_line(const region_t *r, float x0, float y0, float x1, float y1,
                     uint32_t rgba);
void     render_end_frame(void);         /* shows the frame, waits for vsync */
uint32_t render_frame(void);             /* display frame number; jumps when
                                            a frame is missed */
float    render_fps(void);
void     render_exit(void);

#endif
