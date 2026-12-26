#include "speed.h"
#include "config.h"
#include <math.h>

#define RATE      4000u
#define WINDOW    200u   /* samples: 50 ms, so the filters are 20 Hz apart */
#define STEP_HZ   (RATE / WINDOW)
#define SETTLE_MS 400u   /* after a new voltage */
#define WINDOWS   20u    /* in one round */
#define ROUND_MS  5000u  /* longer means that something keeps disturbing it */
#define ROUNDS    6u
#define GOOD_PM   15     /* near enough, per mille */
#define LOW_PC    70u    /* where to look, around the right speed */
#define HIGH_PC   190u
#define HIGH_HZ   1950u  /* half the rate is the end */
#define CLEAR     4u     /* the ripple must stand out this much from the rest. MEASURE */
#define AIR_MA    500u   /* more isn't running in the air */
#define AIR_LEAST_MA 60u
#define SLIP_PC   75u    /* of the current in the air. The bare motor takes about 60. MEASURE */
#define SLIP_MS   1500u

bool speed_trim_valid(uint32_t trim) { return trim >= CFG_TRIM_MIN && trim <= CFG_TRIM_MAX; }

void speed_init(speed_t *s, uint32_t trim, uint32_t air_ma)
{
    *s = (speed_t){ .trim = speed_trim_valid(trim) ? (uint16_t)trim : 1000u };
    s->before = s->trim;
    if (air_ma >= AIR_LEAST_MA && air_ma <= AIR_MA) s->air_ma = (uint16_t)air_ma;
}

bool speed_slips(const speed_t *s) { return s->light_ms >= SLIP_MS; }

bool speed_busy(const speed_t *s) { return s->step == SPEED_BUSY; }

static void leave(speed_t *s, speed_step_t step)
{
    if (s->step == SPEED_BUSY && step != SPEED_DONE) s->trim = s->before;
    s->step = step;
}

void speed_cancel(speed_t *s) { leave(s, SPEED_OFF); }
void speed_push(speed_t *s) { if (s->step != SPEED_BUSY) s->step = SPEED_AIR; }

/* What the ripple should be at the right speed. */
static uint32_t wanted_hz(const app_t *a) { return a->cart->air_hz[a->level] * a->cart->ripple_x100 / 100u; }

static void clear_window(speed_t *s)
{
    s->n = 0;
    for (unsigned i = 0; i < s->bins; i++) s->s1[i] = s->s2[i] = 0;
}

static void begin_round(speed_t *s, const app_t *a)
{
    uint32_t want = wanted_hz(a);
    s->level = a->level;
    s->first = (uint16_t)(want * LOW_PC / 100u / STEP_HZ);
    uint32_t high = want * HIGH_PC / 100u;
    if (high > HIGH_HZ) high = HIGH_HZ;
    s->bins = (uint16_t)(high / STEP_HZ - s->first + 1u);
    if (s->bins > SPEED_BINS) s->bins = SPEED_BINS;
    for (unsigned i = 0; i < s->bins; i++) {
        s->coef[i] = (int32_t)lroundf(32768.0f * cosf(6.2831853f * (float)(s->first + i) / (float)WINDOW));
        s->power[i] = 0;
    }
    s->wait_ms = s->round_ms = s->i_sum = 0;
    s->windows = 0;
    s->mean = 0;
    clear_window(s);
}

static void add(speed_t *s, uint32_t uv)
{
    int32_t x = (int32_t)(uv > 400000u ? 400000u : uv) / 10;
    s->mean += (x * 64 - s->mean) / 64;
    x -= s->mean / 64;
    for (unsigned i = 0; i < s->bins; i++) {
        int32_t v = x + (int32_t)(((int64_t)s->coef[i] * s->s1[i]) >> 14) - s->s2[i];
        s->s2[i] = s->s1[i];
        s->s1[i] = v;
    }
    if (++s->n < WINDOW) return;
    for (unsigned i = 0; i < s->bins; i++) {
        int64_t p = (int64_t)s->s1[i] * s->s1[i] + (int64_t)s->s2[i] * s->s2[i]
                  - (((int64_t)s->coef[i] * s->s1[i]) >> 14) * s->s2[i];
        if (p > 0) s->power[i] += (uint64_t)p >> 8;
    }
    s->windows++;
    clear_window(s);
}

/* The mean of everything but the peak. */
static uint64_t rest_of(const speed_t *s, unsigned peak)
{
    uint64_t rest = 0;
    unsigned n = 0;
    for (unsigned i = 0; i < s->bins; i++)
        if (i + 2 < peak || i > peak + 2) { rest += s->power[i]; n++; }
    return rest / n;
}

/* 0 if nothing stands out. */
static uint16_t find_ripple(const speed_t *s)
{
    unsigned best = 0;
    for (unsigned i = 1; i < s->bins; i++) if (s->power[i] > s->power[best]) best = i;
    uint64_t rest = rest_of(s, best);
    if (s->power[best] / CLEAR < rest || !s->power[best]) return 0;
    /* Windings that aren't alike add a ripple 4 times a turn. If this is that one, there is another
     * at one and a half times its frequency, and that is the right one. */
    unsigned six = (s->first + best) * 3u / 2u - s->first, near = 0;
    for (unsigned i = six - 1; i <= six + 2 && i + 2 < s->bins; i++)
        if (!near || s->power[i] > s->power[near]) near = i;
    if (near && s->power[near] / CLEAR >= rest) best = near;
    if (best < 2 || best + 2 >= s->bins) return 0; /* it may lie outside */

    uint64_t sum = 0, at = 0;
    for (unsigned i = best - 2; i <= best + 2; i++) { sum += s->power[i]; at += s->power[i] * (s->first + i); }
    return (uint16_t)(at * STEP_HZ / sum);
}

static void watch_for_slip(speed_t *s, const app_t *a)
{
    if (a->state != ST_RUN || s->step == SPEED_BUSY || !s->air_ma || a->cart->mode != DRIVE_DC) s->light_ms = 0;
    else if (!app_steady(a)) return; /* starting, or in a dip: it says nothing */
    else if (a->i_avg / 16u >= s->air_ma * SLIP_PC / 100u) s->light_ms = 0;
    else if (s->light_ms < SLIP_MS) s->light_ms++;
}

bool speed_step(speed_t *s, const app_t *a, const uint32_t uv[SPEED_SAMPLES], bool even)
{
    watch_for_slip(s, a);
    if (s->step == SPEED_AIR && a->state == ST_RUN) {
        if (a->cart->mode != DRIVE_DC || !a->cart->ripple_x100) { leave(s, SPEED_FAILED); return false; }
        s->before = s->trim;
        s->trim = 1000u; /* the last motor's says nothing about this one */
        s->round = 0;
        s->step = SPEED_BUSY;
        begin_round(s, a);
        return false;
    }
    if (s->step != SPEED_BUSY) return false;
    if (a->state != ST_RUN || ++s->round_ms > ROUND_MS) { leave(s, SPEED_FAILED); return false; }
    if (!app_steady(a) || a->level != s->level) { begin_round(s, a); return false; }
    if (++s->wait_ms <= SETTLE_MS) return false;
    s->i_sum += a->i_ma;
    if (!even) { clear_window(s); return false; }
    for (unsigned i = 0; i < SPEED_SAMPLES; i++) add(s, uv[i]);
    if (s->windows < WINDOWS) return false;

    s->hz = find_ripple(s);
    uint32_t air = s->i_sum / (s->wait_ms - SETTLE_MS);
    uint32_t want = wanted_hz(a);
    if (!s->hz || air < AIR_LEAST_MA || air > AIR_MA || ++s->round > ROUNDS) { leave(s, SPEED_FAILED); return false; }
    int32_t off = (int32_t)((s->hz * 1000u + want / 2u) / want) - 1000;
    if (off >= -GOOD_PM && off <= GOOD_PM) {
        s->step = SPEED_DONE;
        s->air_ma = (uint16_t)air;
        return true;
    }
    uint32_t trim = s->trim * want / s->hz;
    if (!speed_trim_valid(trim)) { leave(s, SPEED_FAILED); return false; } /* not the right kind of motor */
    s->trim = (uint16_t)trim;
    begin_round(s, a);
    return false;
}
