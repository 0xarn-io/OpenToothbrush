#include "screen.h"
#include <string.h>

void screen_clear(screen_t *s) { memset(s, 0, sizeof *s); }

void screen_fill(screen_t *s, int x, int y, int w, int h)
{
    for (int j = y < 0 ? 0 : y; j < y + h && j < SCREEN_H; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < SCREEN_W; i++)
            s->dots[i + j / 8 * SCREEN_W] |= (uint8_t)(1u << (j % 8));
}

int screen_text(screen_t *s, int x, int y, int scale, const char *text)
{
    for (; *text; text++, x += 8 * scale) {
        if (*text < FONT_FIRST || *text > FONT_LAST) continue;
        const uint8_t *g = font8x8[*text - FONT_FIRST];
        for (int r = 0; r < 8; r++)
            for (int c = 0; c < 8; c++)
                if (g[r] >> c & 1) screen_fill(s, x + c * scale, y + r * scale, scale, scale);
    }
    return x;
}

int screen_text_width(int scale, const char *text) { return (int)strlen(text) * 8 * scale; }
