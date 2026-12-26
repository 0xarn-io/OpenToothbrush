#include "cartridge.h"
#include <stddef.h>

/* ID resistor to ground inside the cartridge, 10k pull-up on the handle board.
 *   spare                          1k     code  372
 *   B  Sonicare-type               3.3k   code 1016
 *   C  reserved: Xiaomi, Soocas    5.6k   code 1470
 *   A  Oral-B classic round head   10k    code 2048
 *   D  reserved: Oral-B iO         18k    code 2633
 *   E  reserved: another sonic     33k    code 3143
 *   spare                          68k    code 3570
 * A reserved cartridge doesn't run until it has an entry below. Everything about a
 * drive is set per entry. DRIVE_AC is meant for 90 to 400 Hz.
 * The driver limits the current by itself from 2.0 A. While it does, the reading
 * is too low, so every limit here must be well below that.
 * All voltages, currents and times are MEASURE values: no motor has been tested. */
static const cartridge_t table[] = {
    { /* A: a 130 size toy motor with 9:22 gears and a crank, one crank turn per swing. 70 swings a second
         are 4200 rpm at the crank and 10,270 at the motor. Taken from sellers' figures: about 15,000 rpm and 0.18 A at
         3 V with no load, and a winding of about 1.1 ohm. The driver, shunt and wires add about 0.4.
         Motors differ, see plus/speed.h.
         r_comp must stay below the real resistance, or the motor speeds up under load, and cheap
         motors may have less than 1.1. In simulation these values give 70 swings with no brush and 66 in
         normal use. The lower levels aim at 50 and 60.
         Starting under heavy pressure takes 1.5 to 1.9 A for a moment, and more than 1 A for up to
         0.4 s, because the slotted rocker has a quick stroke. Hence the limits for starting. A jam
         at the start is still stopped by the stall limit. CHECK on the board that 1.8 A can be read
         before the driver limits.
         i_stall_ma isn't higher because the driver's own limiting makes a jam read low: 0.97 A in
         the tests with 0.8 ohm in total.
         The current ripples 6 times in a turn of the motor, so 6 x 22 / 9 times in a swing. */
      .id_code = 2048, .mode = DRIVE_DC, .motor_mv = { 1550, 1820, 2100 },
      .r_comp_mohm = 900, .boost_max_mv = 900,
      .i_hard_ma = 1200, .i_start_ma = 1800, .i_stall_ma = 950, .stall_ms = 300, .start_stall_ms = 500, .i_min_ma = 40,
      .air_hz = { 50, 60, 70 }, .ripple_x100 = 1467,
      .i_press_ma = 0 },
    { /* B: sonic motor, reversed at the head's frequency. */
      .id_code = 1016, .mode = DRIVE_AC, .motor_mv = { 2300, 2600, 2900 }, .freq_hz = 260,
      .sweep_lo_hz = 0, .sweep_hi_hz = 0, /* 220 to 360 once proven on a bench */
      .i_hard_ma = 1200, .i_start_ma = 1200, .i_stall_ma = 800, .stall_ms = 300, .start_stall_ms = 300, .i_min_ma = 40,
      .i_press_ma = 0 },
};
#define ID_TOLERANCE 200u /* 1 % resistors move the code by about 20. Don't widen:
                           * the closest two IDs are 427 apart */

const cartridge_t *cartridge_from_id(uint16_t code)
{
    for (unsigned i = 0; i < sizeof table / sizeof table[0]; i++) {
        unsigned c = table[i].id_code;
        if (code + ID_TOLERANCE >= c && code <= c + ID_TOLERANCE) return &table[i];
    }
    return NULL;
}
