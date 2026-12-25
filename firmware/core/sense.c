#include "sense.h"
#include "config.h"

uint16_t sense_mv(uint16_t code, uint16_t vref_code)
{
    if (sense_batt_mv(vref_code) == 0) return 0;
    return (uint16_t)((uint32_t)code * CFG_VREFINT_MV / vref_code);
}

/* The board turns the charger's two outputs into one level: 1.3 V charging,
 * 2.1 V finished, 3.0 V neither. */
charger_t sense_charger(uint16_t mv)
{
    if (mv < 650u) return CHG_NONE;
    if (mv < 1730u) return CHG_ACTIVE;
    if (mv < 2550u) return CHG_DONE;
    return CHG_IDLE;
}

uint16_t sense_batt_mv(uint16_t vref_code)
{
    /* Below this the supply would read above 6.5 V, which is impossible here. */
    if (vref_code < 750u || vref_code > ADC_FULL) return 0;
    return (uint16_t)(CFG_VREFINT_MV * ADC_FULL / vref_code);
}

/* 10k B3950 NTC to ground, 10k to the bias rail. Codes from -20 C to 80 C in
 * steps of 10 C. tests/test_core.c recomputes the table from the formula. */
#define T0 (-20)
#define STEP 10
static const uint16_t ntc[] = { 3740, 3495, 3156, 2738, 2278, 1825, 1419, 1081, 815, 613, 462 };
#define N (sizeof ntc / sizeof ntc[0])

int16_t sense_temp_c(uint16_t code)
{
    if (code > 4000u || code < 100u) return TEMP_INVALID;
    if (code >= ntc[0]) return T0;
    for (unsigned i = 1; i < N; i++) {
        if (code >= ntc[i]) {
            unsigned span = ntc[i - 1] - ntc[i];
            unsigned part = ntc[i - 1] - code;
            return (int16_t)(T0 + (int)((i - 1) * STEP + (part * STEP + span / 2) / span));
        }
    }
    return T0 + (int16_t)((N - 1) * STEP);
}

uint16_t sense_ntc_code(int16_t c)
{
    if (c == TEMP_INVALID) return 0;
    if (c <= T0) return ntc[0];
    unsigned up = (unsigned)(c - T0), i = up / STEP;
    if (i >= N - 1) return ntc[N - 1];
    return (uint16_t)(ntc[i] - (ntc[i] - ntc[i + 1]) * (up % STEP) / STEP);
}

uint16_t sense_current_ma(uint16_t code, uint16_t zero, uint16_t batt_mv)
{
    if (code <= zero) return 0;
    /* uV / mohm = mA. Ordered so that no step exceeds 32 bits. */
    uint32_t ma = (uint32_t)(code - zero) * batt_mv * 100u / ADC_FULL * 10u / CFG_SHUNT_MOHM;
    return ma > 65535u ? 65535u : (uint16_t)ma;
}
