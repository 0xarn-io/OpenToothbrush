/* Cell voltage, motor current and cartridge ID. */
#ifndef ANALOG_H
#define ANALOG_H
#include "readings.h"
void analog_init(void);
void analog_restart(void);              /* after sleep */
bool analog_read(readings_t *r);        /* every ms; false if a conversion failed */
uint16_t analog_cell_mv(void);          /* takes a moment; 0 if it failed */
bool analog_ready(void);                /* every channel has settled */
#endif
