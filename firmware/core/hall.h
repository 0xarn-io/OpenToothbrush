/* Turns a linear Hall sensor into a button. The magnet moves only 1.5 mm, so the
 * field rises about 1.7 times on a press and part tolerances are larger than
 * that. The code therefore learns the resting level and looks for a rise.
 *
 * Call hall_update() once per sample. Keep the struct through sleep, so that the
 * learned level survives. */
#ifndef HALL_H
#define HALL_H
#include "types.h"
typedef struct {
    int32_t rest_x64;  /* learned resting level, mV x 64 */
    uint16_t mv;       /* last sample, for tools/bench_read.py */
    uint16_t held;     /* ms spent pressed */
    uint16_t since;    /* ms since the level was last adjusted */
    uint8_t agree;
    bool primed, pressed;
} hall_t;

/* `mv`: sensor output. It must be a true voltage, because the sensor doesn't
 * follow the supply. `rising`: it goes up when the magnet comes closer. `ms`:
 * time since the last sample. */
bool hall_update(hall_t *h, uint16_t mv, bool rising, uint16_t ms);
#endif
