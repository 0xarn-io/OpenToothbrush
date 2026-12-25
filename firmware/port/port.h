/* Everything a new controller has to provide. */
#ifndef PORT_H
#define PORT_H
#include "types.h"

wake_t port_boot(void);              /* pins safe; sleeps here until there is work */
void port_start(void);               /* clocks, ADC, timers, tick, watchdog */
void port_wait_tick(void);           /* until the next 1 ms tick */
void port_read(in_t *in);
void port_write(const out_t *out);
void port_checkin(void);             /* feeds the guard and the watchdog */
void port_sleep(void) __attribute__((noreturn)); /* resets into port_boot */
#endif
