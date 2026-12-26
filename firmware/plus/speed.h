/* Finds the motor's real speed without a sensor, and trims its voltage to it. For after a motor swap:
 * motors of the same size from different sellers can differ by 15 % and more.
 *
 * A small motor's current has a ripple, because its brushes switch from one winding to the next: 6
 * times in each turn with the usual 3 poles. That ripple is looked for in the current. */
#ifndef SPEED_H
#define SPEED_H
#include "app.h"

#define SPEED_SAMPLES 4u  /* of the current in every ms, evenly spaced: 4000 a second */
#define SPEED_BINS    64u

typedef enum { SPEED_OFF, SPEED_AIR, SPEED_BUSY, SPEED_DONE, SPEED_FAILED } speed_step_t;

typedef struct {
    speed_step_t step;
    uint16_t trim;        /* in use, per mille */
    uint16_t before;      /* the one to go back to */
    uint8_t round, level;
    uint16_t hz;          /* of the ripple, last measured */
    uint16_t air_ma;      /* motor current in the air; 0 = not known */
    uint16_t light_ms;    /* it has been well below that */
    uint32_t wait_ms, round_ms, i_sum;
    /* one narrow filter (Goertzel) for each frequency */
    uint16_t first, bins; /* in steps of 20 Hz */
    int32_t coef[SPEED_BINS], s1[SPEED_BINS], s2[SPEED_BINS];
    uint64_t power[SPEED_BINS];
    int32_t mean;
    uint16_t n, windows;
} speed_t;

bool speed_trim_valid(uint32_t trim);
void speed_init(speed_t *s, uint32_t trim, uint32_t air_ma); /* impossible values count as none */
/* The user starts it, then starts the motor with the brush in the air. */
void speed_push(speed_t *s);
void speed_cancel(speed_t *s);
bool speed_busy(const speed_t *s);          /* wants evenly spaced samples, and no dips */
/* Every ms, after app_step(). `uv`: the shunt's voltage. `even`: the samples were taken in time.
 * True: the trim and air_ma are new and should be saved once the motor is off. Give `trim` to
 * app_set_trim() in every step. */
/* The motor runs with less load than the drive alone gives it, so its gear probably slips and the
 * brush stands still. Only known after the speed has been set once. */
bool speed_slips(const speed_t *s);
bool speed_step(speed_t *s, const app_t *a, const uint32_t uv[SPEED_SAMPLES], bool even);
#endif
