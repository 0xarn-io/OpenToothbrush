/* Joystick: a magnet that slides 0.8 mm to each side or is pressed in, read through
 * the wall by a TMAG5273A1 (+-40 mT, 820 counts per mT).
 *
 * Calculated for the 2 mm wall and an N45 magnet: 15.2 mT towards the board at rest, 7.3 mT more
 * when pressed, and 1.8 mT sideways when slid. Tested with 12.5 to 17, at least 6, and 1.6 to 2.2. As with the simple board's button, the code learns the
 * resting field and looks for a change. */
#ifndef JOYSTICK_H
#define JOYSTICK_H
#include "hall.h"
#include "types.h"

/* Which way the sensor sits on the board: the reading that grows when the joystick goes towards the
 * head, and the one that grows when it goes right. On the board, pins 1 to 3 are on the side
 * away from the head. On a breakout that is turned, swap x and y or put a minus here. */
#define JOY_TO_HEAD(x, y)  (x)
#define JOY_TO_RIGHT(x, y) (y)

typedef enum { JOY_NONE, JOY_UP, JOY_DOWN, JOY_LEFT, JOY_RIGHT } joy_dir_t;

typedef struct {
    hall_t press;             /* on the field towards the board, in 0.1 mT */
    int32_t rest_x, rest_y;   /* counts x 64 */
    uint16_t held_ms;
    uint8_t agree;
    joy_dir_t dir, candidate;
} joystick_t;

/* Call once per sample. Returns a direction once, when the joystick arrives there.
 * `press.pressed` holds for as long as it is pressed. Keep the struct through sleep. */
joy_dir_t joystick_update(joystick_t *j, int16_t x, int16_t y, int16_t z, uint16_t ms);

/* Thresholds for the sensor's own wake-up, one for each axis, in its unit of 40/128 mT. They
 * apply to both field directions. False: no resting field is known yet. */
bool joystick_wake_levels(const joystick_t *j, uint8_t level[3]);

/* After deep sleep the chip has forgotten everything, but the sensor still has its wake-up
 * levels and last measurement. This learns the resting field back from them. */
void joystick_restore(joystick_t *j, const uint8_t level[3], int16_t x, int16_t y);

/* Was the sample that woke the chip a press? */
bool joystick_woke_by_press(const joystick_t *j, int16_t z);
#endif
