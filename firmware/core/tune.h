/* Finds the drive frequency at which the motor draws least current, which is
 * where a resonant head should swing most. UNPROVEN on real heads, so it is off
 * in cartridge.c and falls back to the default when the dip is not clear. */
#ifndef TUNE_H
#define TUNE_H
#include "types.h"
#define TUNE_STEP_HZ    10u
#define TUNE_SETTLE_MS  30u
#define TUNE_AVG_MS     50u
#define TUNE_MIN_DIP_PC  8u
typedef struct {
    uint16_t lo, hi, fallback;
    uint16_t freq;
    uint16_t t, n;
    uint32_t sum;
    uint16_t best_f, best_i, worst_i;
    bool done;
} tune_t;
void tune_start(tune_t *t, uint16_t lo, uint16_t hi, uint16_t fallback);
void tune_step(tune_t *t, bool fresh, uint16_t ma); /* every ms until done */
#endif
