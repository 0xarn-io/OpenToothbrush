/* The five buttons, awake and asleep. OK uses nothing but its own pin. */
#ifndef KEYS_H
#define KEYS_H
#include "buttons.h"

/* After deep sleep, `press` tells whether OK ended it, even if it is already released. */
void keys_init(bool from_deep_sleep, bool *press);
/* Every ms. A direction is returned once for each press. */
direction_t keys_read(uint16_t dirs_mv, buttons_t *now);

void keys_ok_done(void); /* see buttons_ok_done() */
void keys_sleep(void);
/* Before each sleep: has somebody pressed? If not, the next change wakes the chip. */
bool keys_wanted(bool *press);
bool keys_all_released(void); /* only then may the chip go into deep sleep */
void keys_wake(void);
#endif
