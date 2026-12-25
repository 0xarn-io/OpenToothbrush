/* The board: which pin does what. This is the file to edit when the pinout
 * changes. Matches the handle board in hardware/electronics (QFN-16).
 *
 *   PA0  output           sensor supply, low = on. Feeds the Hall sensor, the
 *                         cartridge ID and thermistor pull-ups, and the green LED
 *   PA1  TIM1_CH4 (AF13)  bridge IN2
 *   PA2  ADC_IN2          charger state as a level, 0 V when off the dock
 *   PA3  TIM1_CH1 (AF13)  bridge IN1
 *   PA4  ADC_IN4          motor current: 0.080 ohm, then a 100 us filter
 *   PA5  ADC_IN5          cartridge ID
 *   PA6  ADC_IN6          linear Hall sensor (the button)
 *   PA7  ADC_IN7          cell thermistor
 *   PA8  LED              high = red, low = green, input = off
 *   PA12 charger          high = off. Low or floating = on, so a flat cell recovers
 *   PB0  output           bridge sleep, high = awake. Pulled down on the board
 *   PB1  input, pull-up   low = on the dock
 *   PA13, PA14, PF2       SWDIO, SWCLK, reset: leave alone
 *
 * The motor pins must stay on two TIM1 channels. Channel 2 has no pin and times
 * the current measurement. */
#ifndef BOARD_H
#define BOARD_H
#include "regs.h"

#define PIN_SENSORS_N  PORTA, 0
#define PIN_IN1        PORTA, 3
#define PIN_IN2        PORTA, 1
#define MOTOR_AF       13u
#define PIN_DRV_EN     PORTB, 0
#define PIN_STAT       PORTA, 2
#define PIN_I_SENSE    PORTA, 4
#define PIN_ID         PORTA, 5
#define PIN_HALL       PORTA, 6
#define PIN_NTC        PORTA, 7
#define PIN_LED        PORTA, 8
#define PIN_CHG_OFF    PORTA, 12
#define PIN_DOCK_N     PORTB, 1

#define ADC_CH_STAT    2u
#define ADC_CH_I       4u
#define ADC_CH_ID      5u
#define ADC_CH_HALL    6u
#define ADC_CH_NTC     7u

/* Wake line: line number = pin number; port code A=0, B=1, F=2. */
#define WAKE_LINE_DOCK 1u
#define WAKE_PORT_DOCK 1u
#endif
