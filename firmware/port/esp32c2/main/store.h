/* Settings and the last session, in flash. Save only with the motor off. */
#ifndef STORE_H
#define STORE_H
#include "coach.h"
#include "link.h"
#include "settings.h"
void store_load(settings_t *s);        /* standard choices where nothing valid is stored */
void store_save(const settings_t *s);
void store_load_record(record_t *r);   /* after store_load(). Empty if none is stored */
void store_save_record(const record_t *r);
void store_load_calibration(calibration_t *c); /* not valid if none is stored */
void store_save_calibration(const calibration_t *c);
#endif
