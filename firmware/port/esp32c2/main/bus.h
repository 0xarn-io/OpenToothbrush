/* The I2C bus of the touch chip, the display and the strain gauge. If it fails, the motor stops. */
#ifndef BUS_H
#define BUS_H
#include "driver/i2c_master.h"
i2c_master_bus_handle_t bus_init(void);
#endif
