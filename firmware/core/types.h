#ifndef TYPES_H
#define TYPES_H
#include <stdbool.h>
#include <stdint.h>

typedef enum { DRIVE_OFF = 0, DRIVE_DC, DRIVE_AC } drive_mode_t;

/* What the bridge should do now. */
typedef struct {
    drive_mode_t mode;
    uint16_t duty_pm;        /* 0..1000 of the cell voltage */
    uint16_t half_period_us; /* DRIVE_AC only */
} drive_t;

typedef enum { WAKE_POWER_ON = 0, WAKE_BUTTON, WAKE_DOCK, WAKE_WATCHDOG } wake_t;

/* Inputs, refreshed by the port before every 1 ms step. ADC codes are 12 bit
 * and measured against the cell voltage. */
typedef struct {
    bool button;      /* pressed: starts, or stops */
    bool hold_off;    /* stop, and don't start */
    bool dock;        /* dock power present */
    bool chg_active;  /* charger says charging */
    bool chg_done;    /* charger says finished */
    bool adc_ready;   /* every slow channel has been read at least once */
    bool adc_ok;      /* the conversion due in this step completed */
    bool guard_trip;  /* the interrupt-level guard has cut the motor */
    bool i_fresh;     /* i_code is new in this step */
    uint16_t i_code, vref_code, ntc_code, id_code;
} in_t;

typedef struct {
    drive_t drive;
    bool led_green, led_red;
    bool charge_inhibit; /* cut the charger's input */
    bool sleep;          /* nothing left to do: power down */
} out_t;

/* The value is the number of red blinks. */
typedef enum {
    FAULT_NONE = 0,
    FAULT_BATTERY_EMPTY = 1,
    FAULT_CARTRIDGE = 2,   /* none, unknown, or changed while running */
    FAULT_OVERCURRENT = 3, /* stall or short */
    FAULT_MOTOR_OPEN = 4,
    FAULT_TEMPERATURE = 5,
    FAULT_SENSOR = 6,
    FAULT_BATTERY_OVER = 7,
    FAULT_CHARGE_TIME = 8,
    FAULT_INTERNAL = 9 /* watchdog or guard */
} fault_t;
#endif
