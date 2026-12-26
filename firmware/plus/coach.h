/* Tells the user how well they are brushing, from a strain gauge and the motor's load.
 *
 * The gauge is what counts. The motor's load is only a second check: it tells brushing from
 * running in the air. Without a working and calibrated gauge nothing is claimed. */
#ifndef COACH_H
#define COACH_H
#include "app.h"
#include "settings.h"

/* From the gauge's amplifier, whichever it is. */
typedef struct {
    bool ok;         /* there is one, and it answers */
    bool fresh;      /* counts is a new measurement */
    int32_t counts;  /* any scale, sign and zero */
} gauge_t;

/* Kept in flash. Each brush needs its own. Change `format` when changing the layout. */
#define CALIBRATION_FORMAT 1u
typedef struct {
    uint32_t format;
    int32_t zero;    /* counts with nothing touching the brush */
    int32_t span;    /* counts more with CAL_GRAMS on it; may be negative */
    uint32_t air_ma; /* motor current in the air */
} calibration_t;
#define CAL_GRAMS 200
bool calibration_valid(const calibration_t *c);

typedef enum { COACH_NONE, COACH_LIGHT, COACH_GOOD, COACH_HARD } coach_state_t;

/* Calibration waits for the user in ZERO, LOAD and AIR. */
typedef enum { CAL_OFF, CAL_ZERO, CAL_ZERO_BUSY, CAL_LOAD, CAL_LOAD_BUSY, CAL_AIR, CAL_DONE, CAL_FAILED } cal_step_t;

typedef struct {
    calibration_t cal;
    coach_state_t state, candidate;
    uint32_t candidate_ms;
    int32_t avg;          /* counts, filtered */
    bool primed;
    int32_t last_counts;
    uint32_t stale_ms, same_n;
    uint32_t dip_ms;      /* since the last two dips began */
    uint32_t load_x256;   /* motor current, filtered */
    bool air;
    int32_t zero;         /* for this session */
    bool zeroing;
    uint32_t zero_ms, zero_n;
    int64_t zero_sum;

    cal_step_t step;
    calibration_t next;
    uint32_t wait_ms, n;
    int64_t sum;
    int32_t low, high;
} coach_t;

void coach_init(coach_t *c, const calibration_t *cal);
/* Every ms, after app_step(). `moved`: somebody touches the pads, which shakes the brush.
 * True: the calibration changed and should be saved once the motor is off. */
bool coach_step(coach_t *c, const app_t *a, const settings_t *s, const gauge_t *g, bool moved);
bool coach_gauge_ok(const coach_t *c);
int32_t coach_grams(const coach_t *c); /* pressure now; needs a valid calibration */
void coach_cal_push(coach_t *c);       /* the user starts it, or is ready for the next step */
void coach_cal_cancel(coach_t *c);
/* A new motor takes another current in the air. True: it should be saved. Does nothing before the gauge is calibrated. */
bool coach_set_air(coach_t *c, uint32_t ma);

/* Too hard: two short dips in the motor's speed, which the hand feels, again and again while it lasts.
 * True: the speed should be low now. Ask once in every step. */
bool coach_dip(const coach_t *c);
#endif
