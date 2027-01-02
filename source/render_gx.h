/*
 * render_gx.h - shared by the render files only.
 */
#ifndef RENDER_GX_H
#define RENDER_GX_H

#include <grrlib.h>

void render_begin_3d(bool normals);      /* camera, lens and vertex format */
void render_load_model(Mtx model);       /* places what is drawn next */

void  render_words_init(void);
void  render_words_exit(void);
float render_squeeze(void);              /* 1, or less on a wide screen */
void  render_on_screen(const region_t *r, const pigeon_t *p, float *x,
                       float *y);

#endif
