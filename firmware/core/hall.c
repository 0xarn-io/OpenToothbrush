#include "hall.h"
#include "config.h"

bool hall_update(hall_t *h, uint16_t code, bool rising, uint16_t long_press)
{
    int32_t x = (rising ? (int32_t)code : 4095 - (int32_t)code) * 64;
    if (!h->primed) { *h = (hall_t){ .rest_x64 = x, .primed = true }; return false; }

    int32_t rise = x - h->rest_x64;
    bool now = rise >= (h->pressed ? CFG_HALL_RELEASE : CFG_HALL_PRESS) * 64;
    if (now == h->pressed) {
        h->agree = 0;
    } else if (++h->agree >= CFG_HALL_AGREE) {
        h->pressed = now;
        h->agree = 0;
        h->held = 0;
    }

    if (h->pressed) {
        /* Something is stuck, or the magnet has moved for good. */
        if (++h->held >= long_press) { h->pressed = false; h->rest_x64 = x; }
    } else if (rise < 0) {
        h->rest_x64 += rise / 8;  /* falls quickly: a press can't cause this */
    } else if (h->agree == 0) {
        h->rest_x64 += rise / 64; /* rises slowly: follows temperature, not a finger */
    }
    return h->pressed;
}
