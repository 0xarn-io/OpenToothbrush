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
uint32_t store_load_trim(void);        /* of the motor's voltage; 0 if none is stored */
void store_save_trim(uint32_t per_mille);
typedef struct { uint8_t version; } touch_store_t; /* which settings the touch chip holds */
void store_load_touch(touch_store_t *t);
void store_save_touch(const touch_store_t *t);
bool store_load_lock(void);            /* the travel lock */
void store_save_lock(bool on);
#endif
