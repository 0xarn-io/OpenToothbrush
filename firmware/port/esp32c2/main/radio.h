/* Bluetooth: a phone that has been paired can read the last session, the battery and
 * problems. Everything runs in its own low priority tasks. */
#ifndef RADIO_H
#define RADIO_H
#include "link.h"
#include "ui.h"

void radio_init(void);                /* doesn't switch the radio on */
void radio_want(radio_t r);           /* returns at once; the change follows */
bool radio_is_off(void);              /* switched off completely, so the chip may sleep */
void radio_report(const uint8_t report[REPORT_BYTES]); /* what a phone reads from now on */
pair_t radio_pairing(uint32_t *code);
void radio_set_pairing(pair_t p);
#endif
