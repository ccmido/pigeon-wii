/*
 * lesson.h - a short first flight for a new player, started with button 2.
 * Its second step also learns how strongly this player flaps. Nothing here
 * runs unless it is asked for. Pure C.
 */
#ifndef LESSON_H
#define LESSON_H

#include "flap.h"
#include "ground.h"
#include "pigeon.h"
#include "tuning.h"
#include "words.h"

typedef enum { LESSON_OFF, LESSON_LEVEL, LESSON_FLAP, LESSON_FLY, LESSON_GLIDE,
               LESSON_LAND, LESSON_PECK, LESSON_DONE } lesson_step_t;

typedef struct {
    float         impulse[LEARN_FLAPS];  /* g*s */
    int           found;
    uint32_t      seen;                  /* flap_t.count when last looked at */
    flap_params_t before;                /* put back if it is given up */
} learn_t;                               /* one per wing */

typedef struct {
    lesson_step_t step;
    int           frames;                /* what this step waits for */
    int           total;                 /* frames since the lesson began */
    int           grains;                /* eaten before this step */
    int           eaten;                 /* and during it */
    learn_t       right, left;
} lesson_t;                              /* one per player */

void lesson_start(lesson_t *l);
/* Gives up. An unfinished flapping step leaves the wings as they were. */
void lesson_stop(lesson_t *l, flap_t *right, flap_t *left);
bool lesson_running(const lesson_t *l);
void lesson_update(lesson_t *l, const pigeon_t *p, const actions_t *a,
                   flap_t *right, flap_t *left);     /* once per frame */
/* What the pigeon says now, and its numbers. WORDS_COUNT: nothing. */
words_t lesson_words(const lesson_t *l, int numbers[WORDS_NUMBERS]);

#endif
