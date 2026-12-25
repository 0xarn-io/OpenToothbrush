/* The I2C bus of the display and the strain gauge. Nothing that starts or stops the motor uses it. */
#ifndef BUS_H
#define BUS_H
#include "driver/i2c_master.h"
i2c_master_bus_handle_t bus_init(void);
#endif
