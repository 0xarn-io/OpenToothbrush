/* Drawing into memory, in the layout SSD1306-type displays use: one byte is 8 dots
 * down, lowest bit at the top. */
#ifndef SCREEN_DRAW_H
#define SCREEN_DRAW_H
#include "types.h"

#define SCREEN_W 128
#define SCREEN_H 32
#define SCREEN_BYTES (SCREEN_W * SCREEN_H / 8)
#define FONT_FIRST 0x20
#define FONT_LAST  0x7E

typedef struct { uint8_t dots[SCREEN_BYTES]; } screen_t;
extern const uint8_t font8x8[FONT_LAST - FONT_FIRST + 1][8];

void screen_clear(screen_t *s);
void screen_fill(screen_t *s, int x, int y, int w, int h);     /* clips */
int screen_text(screen_t *s, int x, int y, int scale, const char *text); /* returns the x after it */
int screen_text_width(int scale, const char *text);
static inline bool screen_dot(const screen_t *s, int x, int y)
{
    return s->dots[x + y / 8 * SCREEN_W] >> (y % 8) & 1;
}
#endif
