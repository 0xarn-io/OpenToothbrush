#ifndef SENSE_H
#define SENSE_H
#include "types.h"
#define ADC_FULL 4095u
#define TEMP_INVALID INT16_MIN

uint16_t sense_batt_mv(uint16_t vref_code);  /* 0 if the reading is unusable */
int16_t sense_temp_c(uint16_t ntc_code);     /* TEMP_INVALID if open or shorted */
uint16_t sense_current_ma(uint16_t code, uint16_t zero, uint16_t batt_mv);
#endif
