/* OLED with an SSD1306, 128 x 32, on the I2C bus that the touch chip and the strain gauge use too. It has its own
 * low priority task. The brush works the same without a display. */
#ifndef DISPLAY_H
#define DISPLAY_H
#include "driver/i2c_master.h"
#include "ui.h"
void display_init(i2c_master_bus_handle_t bus);
void display_show(const view_t *v);  /* cheap: call every ms */
void display_sleep(void);            /* returns once it is off, or after 100 ms */
#endif
