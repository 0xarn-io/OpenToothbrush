#include "touch.h"
#include <stdlib.h>
#include <string.h>

/* All of these are first guesses. MEASURE, also with water, foam and the motor running. */
#define SILENT_MS     100u   /* no answer from the chip. It is asked every 20 ms */
#define UNREADY_MS    500u   /* it answers, but only that it is adjusting itself */
#define FROZEN_MS     10000u /* not one count of change on any pad */
#define SAY_LOST_MS   1000u  /* a start takes about 0.3 s, which needs no message */
#define TAP_MIN_MS    15u    /* the touch chip has already asked for two readings that agree */
#define TAP_MAX_MS    500u
#define SWIPE_MAX_MS  900u
#define PAIR_MIN_MS   60u    /* shorter gaps are a flickering contact */
#define PAIR_MAX_MS   400u
#define CLEAR_MS      100u   /* nothing touched for this long before touches count again */
#define QUIET_MS      300u   /* nothing touched for this long before the first of two taps */
#define LIFT_MS       3000u  /* covered: ask the user to lift the thumb */
#define COVERED_MS    8000u  /* covered: stop, because a tap couldn't be noticed */
#define ASLEEP_MS     10000u /* motor off: a longer touch doesn't keep the brush awake */

/* In 0.1 mm. The pads cover 15 x 17.5 mm. */
#define SWIPE_Y       30
#define SWIPE_X       18     /* a wide thumb covers both sides, and seems to move less */
#define TAP_MOVE_Y    25
#define PAIR_APART    50
#define TAP_SIGNAL    34u /* counts, all pads together. Two taps that start must be a finger, not a drop */
static const int8_t place_x[PADS] = { 0, 0, -53, 53, 0 };
static const int8_t place_y[PADS] = { 64, -64, 0, 0, 0 };
const uint8_t touch_scale[PADS] = { 150, 150, 150, 150, 100 };

void touch_init(touch_t *t, bool ignore)
{
    *t = (touch_t){ .ignore = ignore, .quiet_ms = QUIET_MS, .lost = true, .silent_ms = SILENT_MS, .unready_ms = UNREADY_MS };
}

static void tick(uint32_t *ms) { if (*ms < UINT32_MAX) ++*ms; }

/* Where the finger is: the middle of all signals. A thumb covers most pads at once. */
static void add_point(touch_t *t, const touch_sample_t *s)
{
    int32_t sum = 0, x = 0, y = 0;
    for (int i = 0; i < PADS; i++) {
        int32_t d = (int32_t)s->signal[i] - s->reference[i];
        if (d <= 0) continue;
        if (d > 1000) d = 1000;
        d = d * touch_scale[i] / 100;
        sum += d;
        x += d * place_x[i];
        y += d * place_y[i];
    }
    if (!sum || t->points == TOUCH_POINTS) return;
    t->point[t->points].x = (int16_t)(x / sum);
    t->point[t->points].y = (int16_t)(y / sum);
    t->point[t->points++].sum = (uint16_t)sum;
}

/* From the first to the last third of the time that the finger was well on. While it lands and
 * lifts, the position means little. */
static bool moved(const touch_t *t, int *dx, int *dy, int *x0, int *y0, unsigned *peak)
{
    unsigned most = 0, from = TOUCH_POINTS, to = 0;
    for (unsigned i = 0; i < t->points; i++) if (t->point[i].sum > most) most = t->point[i].sum;
    for (unsigned i = 0; i < t->points; i++)
        if (2u * t->point[i].sum >= most) { if (from > i) from = i; to = i; }
    if (from == TOUCH_POINTS) return false;
    *peak = most;
    int n = (int)(to - from + 1u) / 3, sx[2] = { 0 }, sy[2] = { 0 };
    if (n < 1) n = 1;
    for (int i = 0; i < n; i++) {
        sx[0] += t->point[from + (unsigned)i].x; sy[0] += t->point[from + (unsigned)i].y;
        sx[1] += t->point[to - (unsigned)i].x;   sy[1] += t->point[to - (unsigned)i].y;
    }
    *x0 = sx[0] / n; *y0 = sy[0] / n;
    *dx = sx[1] / n - *x0; *dy = sy[1] / n - *y0;
    return true;
}

/* The finger has just been lifted. */
static void lifted(touch_t *t, uint32_t gap, bool running)
{
    bool second = t->first && gap >= PAIR_MIN_MS && gap <= PAIR_MAX_MS;
    int dx, dy, x, y;
    unsigned peak;
    t->first = false;
    if (t->held_ms < TAP_MIN_MS || t->held_ms > SWIPE_MAX_MS || !moved(t, &dx, &dy, &x, &y, &peak)) return;
    int ax = abs(dx), ay = abs(dy);
    if (ay >= SWIPE_Y && 2 * ay >= 3 * ax) { t->dir = dy > 0 ? DIR_UP : DIR_DOWN; return; }
    if (ax >= SWIPE_X && 2 * ax >= 3 * ay) { t->dir = dx > 0 ? DIR_RIGHT : DIR_LEFT; return; }
    if (t->held_ms > TAP_MAX_MS) return;
    if (running) { t->stop = true; return; } /* also if it was an unclear swipe */
    if (ax >= SWIPE_X || ay > TAP_MOVE_Y || peak < TAP_SIGNAL) return;
    if (second) {
        t->start = abs(x - t->first_x) <= PAIR_APART && abs(y - t->first_y) <= PAIR_APART;
    } else if (gap >= QUIET_MS) {
        t->first = true;
        t->first_x = (int16_t)x;
        t->first_y = (int16_t)y;
    }
}

static void follow(touch_t *t, const touch_sample_t *s, bool running)
{
    if (s->touched) {
        if (!t->contact) {
            t->contact = true;
            t->held_ms = 0;
            t->points = 0;
        }
        add_point(t, s);
    } else {
        if (t->contact && !t->ignore) lifted(t, t->quiet_ms, running);
        if (t->contact) t->quiet_ms = 0;
        t->contact = t->overlong = false;
        if (t->quiet_ms >= CLEAR_MS) t->ignore = false;
    }
}

static bool healthy(touch_t *t, const touch_sample_t *s)
{
    tick(&t->silent_ms);
    tick(&t->unready_ms);
    tick(&t->frozen_ms);
    if (s) {
        t->silent_ms = 0;
        if (!s->busy) t->unready_ms = 0;
        if (memcmp(s->signal, t->before.signal, sizeof s->signal)) t->frozen_ms = 0;
        t->before = *s;
    }
    if (t->frozen_ms && t->frozen_ms % FROZEN_MS == 0) t->restart = true;
    return t->silent_ms < SILENT_MS && t->unready_ms < UNREADY_MS && t->frozen_ms < FROZEN_MS;
}

void touch_update(touch_t *t, const touch_sample_t *s, bool running)
{
    t->start = t->stop = t->restart = false;
    t->dir = DIR_NONE;

    if (!healthy(t, s)) {
        /* Whatever is touched when it comes back doesn't count. */
        if (!t->lost) t->ignore = true;
        t->lost = true;
        t->first = t->contact = t->overlong = false;
        if (t->ignore) t->quiet_ms = 0;
    } else if (s && !s->busy) {
        t->lost = false;
        follow(t, s, running);
    }
    if (t->lost) tick(&t->lost_ms); else t->lost_ms = 0;
    if (t->contact) tick(&t->held_ms); else tick(&t->quiet_ms);

    if (running && t->contact && t->held_ms >= LIFT_MS) t->overlong = true;
    t->stop |= t->lost || (t->overlong && t->held_ms >= COVERED_MS);
    t->active = t->contact && t->held_ms < ASLEEP_MS;
    t->state = t->lost_ms >= SAY_LOST_MS ? TOUCH_LOST : t->overlong ? TOUCH_LIFT : TOUCH_OK;
}
