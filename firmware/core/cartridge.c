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
    { /* A: FF-180SH-2290 motor with a crank, one motor turn per oscillation. 70 Hz
         at the head is 4200 rpm. The seller gives 6223 rpm and 80 mA at 3 V with no
         load, and 1.8 A stalled, so the winding is about 1.7 ohm. The driver, shunt
         and wires add about 0.4.
         r_comp must stay below the real resistance, or the motor speeds up under
         load. The lowest we expect is 1.65: a cold motor at the low end of its
         tolerance. In simulation these values give 71 Hz with no brush, 67 in
         normal use and 53 pressed hard, with a full cell. The lower levels aim at 50
         and 60 Hz.
         The slotted rocker's quick stroke takes up to 1.3 A for about 60 ms while
         starting under heavy pressure, hence i_start_ma. The stall limit still
         applies then, so a jam at the start is stopped as well. */
      .id_code = 2048, .mode = DRIVE_DC, .motor_mv = { 1510, 1780, 2060 },
      .r_comp_mohm = 1600, .boost_max_mv = 1100,
      .i_hard_ma = 1200, .i_start_ma = 1500, .i_stall_ma = 900, .stall_ms = 300, .i_min_ma = 40,
      .i_press_ma = 0 },
    { /* B: sonic motor, reversed at the head's frequency. */
      .id_code = 1016, .mode = DRIVE_AC, .motor_mv = { 2300, 2600, 2900 }, .freq_hz = 260,
      .sweep_lo_hz = 0, .sweep_hi_hz = 0, /* 220 to 360 once proven on a bench */
      .i_hard_ma = 1200, .i_start_ma = 1200, .i_stall_ma = 800, .stall_ms = 300, .i_min_ma = 40,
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
