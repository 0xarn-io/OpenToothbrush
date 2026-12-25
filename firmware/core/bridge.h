/* Turns a drive request into compare values for a DRV8837 on two PWM channels.
 * Slow decay: one input stays high, the other pulses high for the off part of
 * the cycle (both high = brake). The off part comes first, then the on part. */
#ifndef BRIDGE_H
#define BRIDGE_H
#include "types.h"
typedef struct {
    uint16_t in1, in2; /* output high while counter < value */
    uint16_t sample;   /* counter value at which to sample motor current */
} bridge_t;
bridge_t bridge_compute(uint16_t duty_pm, bool reverse, uint16_t top, uint16_t blank);
#endif
