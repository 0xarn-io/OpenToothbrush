/* Five touch pads in a cross, about the size of a thumb tip: taps, swipes, and when to stop.
 *
 * Starting is hard and stopping is easy. Two separate short taps start the motor, one stops it.
 * If the pads can't be read, or stay covered so that no tap could be noticed, the motor stops. */
#ifndef TOUCH_H
#define TOUCH_H
#include "types.h"

typedef enum { DIR_NONE, DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT } direction_t;

enum { PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_MID, PADS };
/* The case is thicker over the outer pads, so a finger gives a weaker signal there. In percent, what
 * to multiply it by. Also sets each pad's own threshold. MEASURE. */
extern const uint8_t touch_scale[PADS];
#define TOUCH_THRESHOLD(pad) ((uint8_t)(TOUCH_LEVEL * 100u / touch_scale[pad]))
#define TOUCH_LEVEL 22u /* counts. MEASURE: about half of what a finger gives on the middle pad */

typedef struct {
    uint16_t signal[PADS], reference[PADS];
    uint8_t touched; /* one bit for each pad, as the touch chip decided */
    bool busy;       /* it is adjusting itself, so the rest means little */
} touch_sample_t;

typedef enum {
    TOUCH_OK,
    TOUCH_LIFT, /* covered for so long that the motor will stop soon, or just has */
    TOUCH_LOST  /* the touch chip doesn't work */
} touch_state_t;

#define TOUCH_POINTS 48

typedef struct {
    /* Results of touch_update() */
    bool start;          /* for one step */
    bool stop;           /* the motor must be off */
    direction_t dir;     /* a swipe, for one step */
    bool active;         /* the user is touching it */
    bool restart;        /* for one step: the touch chip hangs, reset it */
    touch_state_t state;
    /* Its own */
    uint32_t silent_ms, unready_ms, frozen_ms, lost_ms, held_ms, quiet_ms;
    touch_sample_t before;
    bool lost, contact, ignore, first, overlong;
    int16_t first_x, first_y;
    uint8_t points;
    struct { int16_t x, y; uint16_t sum; } point[TOUCH_POINTS];
} touch_t;

/* `ignore`: a touch that is already there doesn't count. After a touch has woken the brush, it does. */
void touch_init(touch_t *t, bool ignore);
/* Every ms. `s` is a new reading, or NULL. */
void touch_update(touch_t *t, const touch_sample_t *s, bool running);
#endif
