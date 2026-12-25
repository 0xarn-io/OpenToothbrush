/* What the user can change on the display version. The joystick menu, Bluetooth and
 * the stored copy all use this one table. Motor, temperature and charging limits
 * are not here on purpose. */
#ifndef SETTINGS_H
#define SETTINGS_H
#include "app.h"

typedef enum { SET_SPEED, SET_SESSION, SET_BLUETOOTH, SET_SCREEN, SET_DEEP_SLEEP, SET_LIGHT, SET_LEAST, SET_MOST, SET_COUNT } setting_t;
enum { BT_OFF, BT_AFTER_BRUSHING, BT_ALWAYS };
enum { DEEP_NEVER, DEEP_WHEN_EMPTY, DEEP_ALWAYS };
#define SET_OPTIONS 3u
#define NEARLY_EMPTY_MV 3100u  /* at rest. MEASURE. Just above CFG_BATT_START_MV */

typedef struct {
    const char *key;                /* name in storage; never change one */
    const char *name;               /* up to 16 characters, the width of the screen */
    const char *option[SET_OPTIONS]; /* the same */
    uint32_t value[SET_OPTIONS];
    uint8_t standard;
    uint8_t usable;                  /* options offered: the first so many */
} setting_def_t;

typedef struct { uint8_t chosen[SET_COUNT]; } settings_t;

extern const setting_def_t setting_defs[SET_COUNT];

void settings_init(settings_t *s);                                 /* all standard */
bool settings_put(settings_t *s, unsigned item, unsigned option);  /* false: refused, unchanged */
bool settings_step(settings_t *s, unsigned item, int direction);   /* false: already at the end */
uint32_t settings_value(const settings_t *s, setting_t item);
/* Should the chip go into deep sleep now? `rest_mv` is the cell voltage with the motor
 * off, 0 if unknown. Never on the dock: the pin that holds the charger off lets go then. */
bool settings_deep_sleep(const settings_t *s, bool docked, uint16_t rest_mv);
void settings_apply(const settings_t *s, app_t *a);
#endif
