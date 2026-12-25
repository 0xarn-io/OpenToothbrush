/* Drawing into memory, for a display standing upright: 32 dots wide and 128 tall.
 *
 * The panel itself is 128 wide and 32 tall, and one byte is 8 of its dots down, lowest bit at
 * the top. The memory is in its layout, so it can be sent as it is. Its last column is at
 * the bottom, next to the flexible tail, and its first row is on the right. */
#ifndef SCREEN_DRAW_H
#define SCREEN_DRAW_H
#include "types.h"

#define SCREEN_W 32
#define SCREEN_H 128
#define SCREEN_BYTES (SCREEN_W * SCREEN_H / 8)
#define FONT_W 5
#define FONT_FIRST 0x20
#define FONT_LAST  0x7E
#define LINE_CHARS 6 /* letters that fit side by side */
#define DIGIT_W 14
#define DIGIT_H 22

typedef struct { uint8_t dots[SCREEN_BYTES]; } screen_t;
extern const uint8_t font5x8[FONT_LAST - FONT_FIRST + 1][8];

static inline size_t screen_byte(int x, int y) { return (size_t)(y + (SCREEN_W - 1 - x) / 8 * SCREEN_H); }
static inline uint8_t screen_bit(int x) { return (uint8_t)(1u << ((SCREEN_W - 1 - x) % 8)); }
static inline bool screen_dot(const screen_t *s, int x, int y) { return s->dots[screen_byte(x, y)] & screen_bit(x); }

void screen_clear(screen_t *s);
void screen_fill(screen_t *s, int x, int y, int w, int h); /* clips */
/* Letters are 5 x 8 dots, or 5 x 16 when tall. */
void screen_text(screen_t *s, int x, int y, bool tall, const char *text, size_t length);
/* One word on each line, or more where they fit; centred. Returns the number of lines. */
int screen_words(screen_t *s, int y, bool tall, const char *text);
void screen_digit(screen_t *s, int x, int y, int digit);
#endif
