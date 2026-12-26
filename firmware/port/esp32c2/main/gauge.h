/* The strain gauge's amplifier, a NAU7802 on the shared I2C bus. Without one, or with a broken
 * one, everything else works as before and pressure is never judged.
 * Another part only needs another gauge.c. */
#ifndef GAUGE_H
#define GAUGE_H
#include "coach.h"
#include "driver/i2c_master.h"

void gauge_init(i2c_master_bus_handle_t bus);
void gauge_read(gauge_t *g); /* every ms; returns at once. `fresh` once for each measurement */
void gauge_sleep(void);      /* its supply is never switched off, but the bridge's is */
void gauge_wake(void);       /* the first measurement follows about a second later */
#endif
