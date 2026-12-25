#include "buttons.h"

#define STEADY_MS 20u
#define STUCK_MS  10000u
#define FREED_MS  200u   /* a stuck button that flickers is not a press */
#define UNCLEAR   (DIR_RIGHT + 1) /* two at once, or on its way up or down */

/* Resistors 0, 5.1k, 12k and 22k. All levels are below 0.82 V, so that each one also counts as
 * low and wakes the chip. Most pairs of buttons land in the gaps. */
static uint8_t which(uint16_t mv)
{
    static const struct { uint16_t from, to; uint8_t dir; } at[] = {
        { 0, 40, DIR_UP }, { 120, 200, DIR_DOWN }, { 300, 410, DIR_LEFT }, { 530, 660, DIR_RIGHT },
    };
    for (unsigned i = 0; i < sizeof at / sizeof at[0]; i++)
        if (mv >= at[i].from && mv <= at[i].to) return at[i].dir;
    return mv > 750 ? DIR_NONE : UNCLEAR;
}

void buttons_init(buttons_t *b, bool ok_down) { *b = (buttons_t){ .ok_stuck = ok_down }; }

void buttons_ok_done(buttons_t *b) { b->ok_stuck |= b->ok; }

static bool count(uint16_t *ms, uint16_t limit)
{
    if (*ms < limit) ++*ms;
    return *ms >= limit;
}

direction_t buttons_update(buttons_t *b, bool ok_down, uint16_t dirs_mv)
{
    if (ok_down) {
        b->ok_up_ms = 0;
        if (count(&b->ok_down_ms, STUCK_MS)) b->ok_stuck = true;
    } else {
        b->ok_down_ms = 0;
        if (count(&b->ok_up_ms, FREED_MS)) b->ok_stuck = false;
    }
    b->ok = ok_down && !b->ok_stuck;

    uint8_t now = which(dirs_mv);
    direction_t pressed = DIR_NONE;
    if (now != b->candidate) { b->candidate = now; b->same_ms = 0; }
    if (count(&b->same_ms, STEADY_MS)) {
        if (now == DIR_NONE) {
            b->dirs_down_ms = 0;
            b->dirs_stuck = b->blocked = false;
            b->last = DIR_NONE;
        } else if (now != UNCLEAR && !b->blocked && !b->ok && now != b->last) {
            b->last = now;
            pressed = (direction_t)now;
        }
    }
    if (now != DIR_NONE && count(&b->dirs_down_ms, STUCK_MS)) b->dirs_stuck = b->blocked = true;
    /* A thumb on OK may also touch its neighbours. */
    if (b->ok && now != DIR_NONE) b->blocked = true;
    b->active = b->ok || (now != DIR_NONE && !b->dirs_stuck);
    return pressed;
}
