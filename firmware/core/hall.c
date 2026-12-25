#include "hall.h"
#include "config.h"

bool hall_update(hall_t *h, uint16_t mv, bool rising, uint16_t ms)
{
    int32_t x = (rising ? (int32_t)mv : 4095 - (int32_t)mv) * 64;
    if (!h->primed) { *h = (hall_t){ .rest_x64 = x, .primed = true }; return false; }

    h->mv = mv;
    int32_t rise = x - h->rest_x64;
    bool now = rise >= (h->pressed ? CFG_HALL_RELEASE_MV : CFG_HALL_PRESS_MV) * 64;
    if (now == h->pressed) {
        h->agree = 0;
    } else if (++h->agree >= CFG_HALL_AGREE) {
        h->pressed = now;
        h->agree = 0;
        h->held = 0;
    }

    if (h->pressed) {
        /* Something is stuck, or the magnet has moved for good. */
        h->held = (uint16_t)(h->held + ms);
        if (h->held >= CFG_HALL_STUCK_MS) { h->pressed = false; h->rest_x64 = x; }
        return h->pressed;
    }
    h->since = (uint16_t)(h->since + ms);
    if (h->since >= CFG_HALL_LEARN_MS) {
        h->since = 0;
        if (rise < 0) h->rest_x64 += rise / 8;              /* quickly: a press can't cause this */
        else if (h->agree == 0) h->rest_x64 += rise / 64;   /* slowly: temperature, not a finger */
    }
    return false;
}
