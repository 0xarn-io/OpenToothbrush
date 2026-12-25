/* The board: which pin does what. This is the file to edit when the pinout
 * changes. PROVISIONAL: chosen by the firmware before the board was drawn.
 *
 * PY32F002A TSSOP-20
 *   PA0  TIM1_CH3 (AF13)  DRV8837 IN1
 *   PA1  TIM1_CH4 (AF13)  DRV8837 IN2
 *   PA2  output           DRV8837 nSLEEP, with a pull-down on the board
 *   PA3  ADC_IN3          motor current, low-side shunt
 *   PA4  ADC_IN4          cell thermistor to ground, 10k to SENSE_BIAS
 *   PA5  ADC_IN5          cartridge ID to ground, 10k to SENSE_BIAS
 *   PA6  output           SENSE_BIAS, off in sleep
 *   PA7  input, pull-up   charger CHRG, open drain, low = charging
 *   PB0  input, pull-up   charger DONE, open drain, low = finished
 *   PB1  input, pull-down dock power present, through a divider, taken BEFORE
 *                         the switch that PF0 controls
 *   PB2  input, pull-up   Hall switch, low = magnet present
 *   PB3  output           green LED, high = on
 *   PB6  output           red LED, high = on
 *   PF0  output           high = cut the charger's input. The board must default
 *                         to charging when this floats, so a flat cell recovers
 *   PA13, PA14, PF2       SWDIO, SWCLK, reset: leave alone
 *
 * The motor pins must stay on two TIM1 channels, and the wake pins must keep
 * different numbers, because PA1 and PB1 would share one wake line. */
#ifndef BOARD_H
#define BOARD_H
#include "regs.h"

#define PIN_IN1        PORTA, 0
#define PIN_IN2        PORTA, 1
#define MOTOR_AF       13u
#define PIN_DRV_EN     PORTA, 2
#define PIN_I_SENSE    PORTA, 3
#define PIN_NTC        PORTA, 4
#define PIN_ID         PORTA, 5
#define PIN_BIAS       PORTA, 6
#define PIN_CHRG       PORTA, 7
#define PIN_DONE       PORTB, 0
#define PIN_DOCK       PORTB, 1
#define PIN_BUTTON     PORTB, 2
#define PIN_GREEN      PORTB, 3
#define PIN_RED        PORTB, 6
#define PIN_INHIBIT    PORTF, 0

#define ADC_CH_I       3u
#define ADC_CH_NTC     4u
#define ADC_CH_ID      5u

/* Wake lines: line number = pin number; port code A=0, B=1, F=2. */
#define WAKE_LINE_BUTTON 2u
#define WAKE_PORT_BUTTON 1u
#define WAKE_LINE_DOCK   1u
#define WAKE_PORT_DOCK   1u
#endif
