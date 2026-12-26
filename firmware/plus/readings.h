/* Turns the display version's readings into the inputs core/ expects. The simple
 * board measures against the cell voltage, so core/ takes ratios of it. This chip
 * measures true voltages. */
#ifndef READINGS_H
#define READINGS_H
#include "types.h"

typedef struct {
    uint16_t cell_mv;   /* 0 if unusable */
    uint32_t shunt_uv;  /* motor shunt, averaged by the board's filter */
    uint32_t fast_uv[4]; /* the same shunt voltage, 250 us apart... */
    bool even;           /* ...if this is true */
    uint16_t id_mv;     /* cartridge ID, 10k from the 3.3 V supply */
    int16_t temp_c;     /* TEMP_INVALID if the sensor failed or is out of date */
} readings_t;

void readings_to_inputs(const readings_t *r, in_t *in);

/* From the chip's own sensor, in C. Anything outside -20 to 80 is a fault. */
int16_t chip_temp_c(float measured);

/* The charger's own state isn't wired to the chip, so "full" is worked out from the
 * cell voltage: it climbs steeply at the end of a charge, then falls back when the
 * charger stops. */
typedef struct { uint16_t high_ms, low_ms; uint32_t since_ms; bool topped, done; } charge_watch_t;
void charge_watch(charge_watch_t *w, bool docked, bool inhibited, uint16_t cell_mv); /* every ms */
#endif
