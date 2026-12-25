/* Motor bridge, the 1 ms tick, and the guard that can cut the motor by itself. */
#ifndef MOTOR_H
#define MOTOR_H
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "types.h"

void motor_pins_safe(void);            /* first thing after a reset */
void motor_init(TaskHandle_t ticked);  /* that task is notified every ms */
void motor_awake(void);                /* powers the bridge, starts the tick, resets the guard */
void motor_asleep(void);
void motor_write(const drive_t *d);
void motor_checkin(void);
bool motor_guard_tripped(void);
#endif
