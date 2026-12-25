/* The TMAG5273A1: joystick and board temperature. It has its own task, because a
 * transfer takes a while and a stuck bus must not stop the motor control. */
#ifndef SENSOR_H
#define SENSOR_H
#include "driver/i2c_master.h"
#include "joystick.h"

typedef struct {
    bool ok;         /* answered recently. If false, nothing else is valid */
    bool pressed;
    bool moved;      /* pressed or pushed to a side */
    int16_t temp_c;
} sensor_t;

/* The bus is shared with the display. After deep sleep, `press` tells whether it was
 * ended by a press. */
i2c_master_bus_handle_t sensor_init(bool from_deep_sleep, bool *press);
void sensor_read(sensor_t *s);        /* call every ms */
joy_dir_t sensor_direction(void);     /* one queued movement, or JOY_NONE */
bool sensor_sleep(void);              /* it watches by itself and pulls PIN_JOY_N low.
                                         False: it doesn't answer and can't wake the chip */
bool sensor_answers(void);
bool sensor_wake(void);               /* true if it was a press that woke the chip */
#endif
