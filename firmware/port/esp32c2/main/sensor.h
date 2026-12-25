/* The TMAG5273A1: joystick and board temperature. It has its own task, because a
 * transfer takes a while and a stuck bus must not stop the motor control. */
#ifndef SENSOR_H
#define SENSOR_H
#include "joystick.h"

typedef struct {
    bool ok;         /* answered recently. If false, nothing else is valid */
    bool pressed;
    bool moved;      /* pressed or pushed to a side */
    int16_t temp_c;
} sensor_t;

void sensor_init(void);
void sensor_read(sensor_t *s);        /* call every ms */
joy_dir_t sensor_direction(void);     /* one queued movement, or JOY_NONE */
bool sensor_sleep(void);              /* it watches by itself and pulls PIN_JOY_N low.
                                         False: it doesn't answer and can't wake the chip */
bool sensor_wake(void);               /* true if it was a press that woke the chip */
#endif
