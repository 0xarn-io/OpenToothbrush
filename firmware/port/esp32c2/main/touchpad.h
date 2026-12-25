/* The touch chip: Microchip MTCH2120, five pads and a driven shield around them. */
#ifndef TOUCHPAD_H
#define TOUCHPAD_H
#include "driver/i2c_master.h"
#include "touch.h"

void touchpad_init(i2c_master_bus_handle_t bus, bool from_deep_sleep);
bool touchpad_read(touch_sample_t *s); /* false: nothing new */
void touchpad_restart(void);
bool touchpad_settled(void);           /* it works, or has had a fair chance to */

/* Between touchpad_sleep() and touchpad_wake(), the chip watches the pads by itself. */
void touchpad_sleep(void);
bool touchpad_wanted(void); /* is somebody touching it? If not, the next touch wakes the chip */
void touchpad_check(void);  /* once a minute: reset it if it doesn't answer */
bool touchpad_armed(void);  /* a touch would wake the chip from deep sleep */
void touchpad_wake(void);
#endif
