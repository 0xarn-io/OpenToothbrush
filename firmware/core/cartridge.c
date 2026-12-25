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
    { /* A: FF-180SH motor with a crank, one motor turn per oscillation. 70 Hz at
         the head is 4200 rpm. The seller gives 6300 rpm at 3 V with no load, so
         2100 mV sets the speed and the current term makes up for winding
         resistance: about 1.5 ohm by the brief's 2 A stall estimate, plus 0.4
         for driver and shunt. Compensating all of it would be unstable, so 1.4
         is used. */
      .id_code = 2048, .mode = DRIVE_DC, .motor_mv = 2100,
      .r_comp_mohm = 1400, .boost_max_mv = 800,
      .i_hard_ma = 1200, .i_stall_ma = 900, .stall_ms = 300, .i_min_ma = 40,
      .i_press_ma = 0 },
    { /* B: sonic motor, reversed at the head's frequency. */
      .id_code = 1016, .mode = DRIVE_AC, .motor_mv = 2900, .freq_hz = 260,
      .sweep_lo_hz = 0, .sweep_hi_hz = 0, /* 220 to 360 once proven on a bench */
      .i_hard_ma = 1200, .i_stall_ma = 800, .stall_ms = 300, .i_min_ma = 40,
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
