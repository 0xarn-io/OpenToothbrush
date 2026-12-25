/* The light ring's WS2812B-2020-V6 LEDs (NeoPixels) in a chain, all alike. They share the pin that is used for flashing the chip. */
#ifndef LIGHT_H
#define LIGHT_H
#include "coach.h"

void light_init(void);          /* and dark. From here on there is no serial output */
void light_show(light_t l);     /* every ms; returns at once */
void light_sleep(void);         /* dark, and the pin held low */
void light_wake(void);
#endif
