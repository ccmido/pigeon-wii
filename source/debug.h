/*
 * debug.h - the calibration screen (F-20), editing thresholds (F-21) and the
 * recording controls.
 */
#ifndef DEBUG_H
#define DEBUG_H

#include "player.h"

void debug_defaults(player_t *p);        /* tuning.h values, counts to 0 */
void debug_update(player_t *p, uint32_t frame);
void debug_draw(const player_t *p);
void debug_leave(void);                  /* drops a recording in progress */

#endif
