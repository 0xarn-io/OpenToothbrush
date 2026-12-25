/* When the radio may be on, and what a phone can read. The phone can only read: it can't
 * start the motor or change anything. */
#ifndef LINK_H
#define LINK_H
#include "app.h"
#include "settings.h"

#define LINK_AFTER_MS 120000u /* open for this long after brushing */
#define LINK_PAIR_MS   60000u /* and for this long when a phone is being paired */

/* The last session. Kept in flash, so change `format` when changing the layout. */
#define RECORD_FORMAT 1u
typedef struct {
    uint8_t format;
    uint8_t finished;   /* ran to the end */
    uint8_t level;
    uint8_t problem;    /* the last fault; 0 once a session has worked again */
    uint32_t count;     /* sessions so far */
    uint16_t seconds;
} record_t;

typedef enum { RADIO_OFF, RADIO_ON, RADIO_PAIR } radio_t;

typedef struct {
    state_t before;
    uint32_t open_ms, pair_ms; /* time left */
    uint32_t run_ms, session_ms;
    uint8_t level;
} link_t;

/* Every ms, after app_step(). True: the record changed and should be saved. */
bool link_step(link_t *l, const app_t *a, record_t *r);
void link_pair(link_t *l);      /* the user asked for it with the joystick */
void link_paired(link_t *l);    /* done: leaves the radio on as after brushing */
radio_t link_radio(const link_t *l, const app_t *a, const settings_t *s);

/* What a phone reads, 15 bytes, lowest byte first:
 *  0 format, 1   1 battery in %, in steps of 25   2 problem number, 0 = none   3 speed, 0 to 2
 *  4-5 length of the last session in s   6 finished   7-10 sessions so far
 *  11-14 seconds since the last session, FFFFFFFF = unknown */
#define REPORT_BYTES 15
#define AGE_UNKNOWN UINT32_MAX
void link_report(uint8_t out[REPORT_BYTES], const record_t *r, uint8_t bars, uint8_t level, uint32_t age_s);
#endif
