/* Five buttons under a rubber pad. OK has a pin of its own. The four directions share an analog
 * pin: 100k to 3.3 V, and each button connects it to ground through its own resistor. */
#ifndef BUTTONS_H
#define BUTTONS_H
#include "types.h"

typedef enum { DIR_NONE, DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT } direction_t;
#define DIRS_RELEASED 3300u /* mV */

typedef struct {
    bool ok;                 /* pressed. core/ filters it */
    bool active;             /* the user is touching something */
    bool ok_stuck, dirs_stuck; /* ignored until it is released */
    uint16_t ok_down_ms, ok_up_ms, dirs_down_ms, same_ms;
    uint8_t candidate, last;
    bool blocked;            /* no direction counts until all are released */
} buttons_t;

/* `ok_down` at power-on: it isn't a press, and is ignored until released. */
void buttons_init(buttons_t *b, bool ok_down);
/* A press that has had its effect: OK counts again after it has been released. */
void buttons_ok_done(buttons_t *b);
/* Every ms. Returns a direction once for each press. */
direction_t buttons_update(buttons_t *b, bool ok_down, uint16_t dirs_mv);
#endif
