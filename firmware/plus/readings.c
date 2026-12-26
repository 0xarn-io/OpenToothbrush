#include "readings.h"
#include "config.h"
#include "sense.h"

#define ID_SUPPLY_MV 3300u
/* MEASURE how much warmer the chip reads than the board around it. At 0 the upper limits act
 * early, and the lower ones late. */
#define CHIP_WARMER_C 0

#define NEAR_FULL_MV  3480u  /* MEASURE. The charger ends at 3550 to 3650 */
#define NEAR_FULL_MS  5000u
#define SETTLED_MV    3450u
#define SETTLED_MS    5000u
#define TOP_UP_MS  1800000u  /* full this long after getting near, whatever the voltage does */

static uint16_t ratio(uint32_t part, uint32_t whole)
{
    uint32_t code = (part * ADC_FULL + whole / 2u) / whole;
    return code > ADC_FULL ? ADC_FULL : (uint16_t)code;
}

void readings_to_inputs(const readings_t *r, in_t *in)
{
    uint32_t cell = r->cell_mv;
    /* Zero is what core/ already treats as an unusable supply reading. */
    in->vref_code = cell > CFG_VREFINT_MV ? ratio(CFG_VREFINT_MV, cell) : 0;
    uint32_t uv = r->shunt_uv < 1000000u ? r->shunt_uv : 1000000u;
    in->i_code = cell ? ratio(uv / 10u, cell * 100u) : 0;
    in->id_code = ratio(r->id_mv, ID_SUPPLY_MV);
    in->ntc_code = sense_ntc_code(r->temp_c);
}

int16_t chip_temp_c(float measured)
{
    if (!(measured >= -20.0f && measured <= 80.0f)) return TEMP_INVALID; /* also if it isn't a number */
    return (int16_t)((int)(measured + 100.5f) - 100 - CHIP_WARMER_C);
}

void charge_watch(charge_watch_t *w, bool docked, bool inhibited, uint16_t cell_mv)
{
    if (!docked) { *w = (charge_watch_t){ 0 }; return; }
    if (inhibited || w->done || cell_mv == 0) return; /* the voltage says nothing now */
    if (!w->topped) {
        w->high_ms = cell_mv >= NEAR_FULL_MV ? (uint16_t)(w->high_ms + 1u) : 0;
        w->topped = w->high_ms >= NEAR_FULL_MS;
        return;
    }
    w->low_ms = cell_mv < SETTLED_MV ? (uint16_t)(w->low_ms + 1u) : 0;
    w->done = w->low_ms >= SETTLED_MS || ++w->since_ms >= TOP_UP_MS;
}
