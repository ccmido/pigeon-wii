/*
 * render_gx.h - shared by the render files only.
 */
#ifndef RENDER_GX_H
#define RENDER_GX_H

#include <grrlib.h>

void render_begin_3d(bool normals);      /* camera, lens and vertex format */
void render_load_model(Mtx model);       /* places what is drawn next */

#endif
