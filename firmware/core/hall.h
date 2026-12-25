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
    int32_t rest_x64;  /* learned resting level, ADC codes x 64 */
    uint16_t held;     /* samples spent pressed */
    uint8_t agree;
    bool primed, pressed;
} hall_t;

/* `rising`: the ADC code goes up when the magnet comes closer. `long_press`:
 * samples after which a press is taken as the new resting level. */
bool hall_update(hall_t *h, uint16_t code, bool rising, uint16_t long_press);
#endif
