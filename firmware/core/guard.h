/* Last line of defence in software. It shares no state with the application and
 * runs in the tick interrupt, so a hung or confused main loop cannot keep the
 * motor on. A trip lasts until reset. */
#ifndef GUARD_H
#define GUARD_H
#include "types.h"
typedef struct {
    uint32_t on_ms;
    uint16_t off_ms;
    volatile uint16_t quiet_ms; /* since the main loop last checked in */
    volatile bool tripped;
} guard_t;

static inline void guard_checkin(guard_t *g) { g->quiet_ms = 0; }
bool guard_tick(guard_t *g, bool motor_on); /* false = cut the motor now */
#endif
