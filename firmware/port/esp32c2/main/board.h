/* Pins of the display version, from hardware/plus.md. */
#ifndef BOARD_H
#define BOARD_H
#include "driver/gpio.h"

#define PIN_CURRENT    GPIO_NUM_0  /* 0.08 ohm shunt behind 1k and 100 nF */
#define PIN_TOUCH_RESET_N GPIO_NUM_1 /* 10k to 3.3 V */
#define PIN_ID         GPIO_NUM_2
#define PIN_CELL       GPIO_NUM_3  /* half the cell voltage */
#define PIN_DOCK_N     GPIO_NUM_4  /* low: on the dock */
#define PIN_TOUCH_N    GPIO_NUM_5  /* low: a touch began or ended. 10k to 3.3 V */
#define PIN_IN1        GPIO_NUM_6
#define PIN_IN2        GPIO_NUM_7
#define PIN_SDA        GPIO_NUM_8
#define PIN_SCL        GPIO_NUM_9
#define PIN_AWAKE      GPIO_NUM_10 /* high: motor bridge and cartridge ID powered */
#define PIN_CHG_OFF    GPIO_NUM_18 /* high: charger off */

/* The 1.3 inch, 64 x 128 display has one of two chips, which look the same from outside. */
#define SCREEN_SH1107  1
#define SCREEN_SSD1312 2
#define SCREEN_CHIP    SCREEN_SH1107
/* 1 turns the picture by 180 degrees. CHECK on the first panel. */
#define SCREEN_TURNED  0
#endif
