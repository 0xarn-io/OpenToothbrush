/* Drawing into memory, for a display standing upright: 64 dots wide and 128 tall. */
#ifndef SCREEN_DRAW_H
#define SCREEN_DRAW_H
#include "types.h"
#include <stddef.h>

#define SCREEN_W 64
#define SCREEN_H 128
#define SCREEN_BYTES (SCREEN_W * SCREEN_H / 8)
#define FONT_FIRST 0x20
#define FONT_LAST  0x7E
#define LETTER_W 10
#define LINE_CHARS 6 /* letters that fit side by side */
#define DIGIT_W 17
#define DIGIT_H 36

typedef struct { uint8_t dots[SCREEN_BYTES]; } screen_t;
extern const uint8_t font5x8[FONT_LAST - FONT_FIRST + 1][8];

/* One byte is 8 dots down, lowest bit at the top. */
static inline size_t screen_byte(int x, int y) { return (size_t)(y / 8 * SCREEN_W + x); }
static inline uint8_t screen_bit(int y) { return (uint8_t)(1u << (y % 8)); }
static inline bool screen_dot(const screen_t *s, int x, int y) { return s->dots[screen_byte(x, y)] & screen_bit(y); }

void screen_clear(screen_t *s);
void screen_fill(screen_t *s, int x, int y, int w, int h); /* clips */
/* Letters are 10 x 16 dots, or 10 x 24 when tall. */
void screen_text(screen_t *s, int x, int y, bool tall, const char *text, size_t length);
/* One word on each line, or more where they fit; centred. Returns the number of lines. */
int screen_words(screen_t *s, int y, bool tall, const char *text);
void screen_digit(screen_t *s, int x, int y, int digit);
void screen_tick(screen_t *s, int x, int y); /* 17 x 13 */

/* The picture in the order in which a display wants it, in pieces of 64 bytes. A page is a row of 8 dots
 * with its bytes from left to right.
 * SCREEN_TALL: the display itself is 64 wide and has 16 pages of 64 bytes.
 * SCREEN_LYING: it is 128 wide, has 8 pages of 128 bytes and stands on its right edge, so its first
 * row is on the right. */
#define PIECE 64
#define PIECES (SCREEN_BYTES / PIECE)
typedef enum { SCREEN_TALL, SCREEN_LYING } screen_order_t;
void screen_piece(uint8_t to[PIECE], const screen_t *s, int piece, screen_order_t order, bool turned);
#endif
