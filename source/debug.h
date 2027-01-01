/*
 * debug.h - the calibration screen (F-20) and its recording controls.
 */
#ifndef DEBUG_H
#define DEBUG_H

#include "input.h"
#include "render.h"

void debug_update(const input_t *in, uint32_t frame);
void debug_draw(const region_t *r, const input_t *in);
void debug_leave(void);                  /* drops a recording in progress */

#endif
