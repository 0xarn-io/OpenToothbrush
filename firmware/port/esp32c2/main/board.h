/* Pins of the display version, from hardware/plus.md. */
#ifndef BOARD_H
#define BOARD_H
#include "driver/gpio.h"

#define PIN_CURRENT    GPIO_NUM_0  /* 0.08 ohm shunt behind 1k and 100 nF */
#define PIN_DIRS       GPIO_NUM_1  /* up, down, left and right, see plus/buttons.h */
#define PIN_ID         GPIO_NUM_2
#define PIN_CELL       GPIO_NUM_3  /* half the cell voltage */
#define PIN_DOCK_N     GPIO_NUM_4  /* low: on the dock */
#define PIN_OK         GPIO_NUM_5  /* low: OK pressed */
#define PIN_IN1        GPIO_NUM_6
#define PIN_IN2        GPIO_NUM_7
#define PIN_SDA        GPIO_NUM_8
#define PIN_SCL        GPIO_NUM_9
#define PIN_AWAKE      GPIO_NUM_10 /* high: motor bridge and cartridge ID powered */
#define PIN_CHG_OFF    GPIO_NUM_18 /* high: charger off */
#define PIN_LIGHT      GPIO_NUM_20 /* also TXD, for flashing */
#define LIGHTS         2           /* in a chain behind the light bar */

/* 1 turns the picture by 180 degrees. At 0 the end of the glass with the flexible tail is at the bottom, towards the
 * thumb. CHECK on the first panel. */
#define SCREEN_TURNED 0
#endif
