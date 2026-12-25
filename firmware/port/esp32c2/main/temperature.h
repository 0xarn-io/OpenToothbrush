/* The chip's own temperature sensor: the temperature of the chip, not of the board or the cell. */
#ifndef TEMPERATURE_H
#define TEMPERATURE_H
#include "types.h"

void temperature_init(void);
int16_t temperature_read(void); /* every ms; TEMP_INVALID if it fails */
void temperature_sleep(void);
void temperature_wake(void);
#endif
