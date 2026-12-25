/* Settings in flash. */
#ifndef STORE_H
#define STORE_H
#include "settings.h"
void store_load(settings_t *s);        /* standard choices where nothing valid is stored */
void store_save(const settings_t *s);  /* only with the motor off */
#endif
