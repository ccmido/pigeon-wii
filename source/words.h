/* Made by tools/make-words.ps1 from tools/words.txt. Do not edit. */
#ifndef WORDS_H
#define WORDS_H

#include <stdint.h>

#define WORDS_LIST(X) \
    X(LEVEL) \
    X(FLAP) \
    X(FLY) \
    X(GLIDE) \
    X(LAND) \
    X(PECK) \
    X(DONE) \
    X(PAUSED) \
    X(NO_REMOTE) \
    X(NO_NUNCHUK) \
    X(WAIT) \
    X(HEIGHT) \
    X(SPEED) \
    X(GRAINS) \
    X(HELP) \
    X(HELP_MUTE)

#define WORDS_ID(name) WORDS_##name,
typedef enum { WORDS_LIST(WORDS_ID) WORDS_COUNT } words_t;
#undef WORDS_ID

#define WORDS_NUMBERS 2     /* the most in one message */
#define WORDS_LINE_H  40
#define WORDS_DIGIT_W 15
#define WORDS_DISC_AT 4     /* a white disc, for round corners */
#define WORDS_DISC_W  48

typedef struct { int16_t x, y, w; } words_piece_t;    /* w 0: a number */
typedef struct { int16_t first, count; } words_line_t;  /* right to left */
typedef struct { int16_t first, count, numbers; } words_message_t;

extern const words_piece_t   WORDS_PIECES[], WORDS_DIGITS[10];
extern const words_line_t    WORDS_LINES[];
extern const words_message_t WORDS_MESSAGES[WORDS_COUNT];

#endif
