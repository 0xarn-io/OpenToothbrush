#include "screen.h"
#include <string.h>

void screen_clear(screen_t *s) { memset(s, 0, sizeof *s); }

void screen_fill(screen_t *s, int x, int y, int w, int h)
{
    for (int j = y < 0 ? 0 : y; j < y + h && j < SCREEN_H; j++)
        for (int i = x < 0 ? 0 : x; i < x + w && i < SCREEN_W; i++)
            s->dots[screen_byte(i, j)] |= screen_bit(j);
}

void screen_text(screen_t *s, int x, int y, bool tall, const char *text, size_t length)
{
    int h = tall ? 3 : 2;
    for (; length--; text++, x += LETTER_W) {
        if (*text < FONT_FIRST || *text > FONT_LAST) continue;
        const uint8_t *g = font5x8[*text - FONT_FIRST];
        for (int r = 0; r < 8; r++)
            for (int c = 0; c < 5; c++)
                if (g[r] >> c & 1) screen_fill(s, x + c * 2, y + r * h, 2, h);
    }
}

int screen_words(screen_t *s, int y, bool tall, const char *text)
{
    int lines = 0;
    while (*text) {
        size_t n = 0, end = 0;
        /* As many whole words as fit. */
        do {
            while (text[n] && text[n] != ' ') n++;
            if (end && n > LINE_CHARS) break;
            end = n;
        } while (text[n++]);
        screen_text(s, (SCREEN_W + 2 - (int)end * LETTER_W) / 2, y, tall, text, end);
        y += tall ? 25 : 17;
        lines++;
        text += end;
        while (*text == ' ') text++;
    }
    return lines;
}

/* Seven bars, as on a clock. */
void screen_digit(screen_t *s, int x, int y, int digit)
{
    enum { T = 4, W = DIGIT_W, H = DIGIT_H, HALF = H / 2 };
    static const uint8_t bars[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    static const int8_t at[7][4] = {
        { 0, 0, W, T }, { W - T, 0, T, HALF + 1 }, { W - T, HALF - 1, T, HALF + 1 }, { 0, H - T, W, T },
        { 0, HALF - 1, T, HALF + 1 }, { 0, 0, T, HALF + 1 }, { 0, HALF - 1, W, T },
    };
    for (int i = 0; i < 7; i++)
        if (bars[digit] >> i & 1) screen_fill(s, x + at[i][0], y + at[i][1], at[i][2], at[i][3]);
}

void screen_tick(screen_t *s, int x, int y)
{
    for (int i = 0; i < 14; i++) screen_fill(s, x + i, y + (i < 5 ? 5 + i : 14 - i) - 1, 3, 4);
}

void screen_piece(uint8_t to[PIECE], const screen_t *s, int piece, screen_order_t order, bool turned)
{
    for (int i = 0; i < PIECE; i++) {
        to[i] = 0;
        for (int b = 0; b < 8; b++) {
            int x = i, y = piece * 8 + b;
            if (order == SCREEN_LYING) {
                x = SCREEN_W - 1 - (piece / 2 * 8 + b);
                y = piece % 2 * PIECE + i;
            }
            if (turned) { x = SCREEN_W - 1 - x; y = SCREEN_H - 1 - y; }
            if (screen_dot(s, x, y)) to[i] |= (uint8_t)(1u << b);
        }
    }
}
