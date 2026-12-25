#include "guard.h"
#include "config.h"

bool guard_tick(guard_t *g, bool motor_on)
{
    if (motor_on) {
        g->off_ms = 0;
        if (++g->on_ms > GUARD_MAX_ON_MS) g->tripped = true;
    } else if (g->off_ms < GUARD_OFF_RESET_MS) {
        /* A quadrant pause is shorter than this, so it doesn't reset the total. */
        if (++g->off_ms == GUARD_OFF_RESET_MS) g->on_ms = 0;
    }
    if (g->quiet_ms >= GUARD_MAIN_TIMEOUT_MS) {
        if (motor_on) g->tripped = true;
    } else {
        g->quiet_ms++;
    }
    return !g->tripped;
}
