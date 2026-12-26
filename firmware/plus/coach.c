#include "coach.h"
#include "config.h"

/* MEASURE all of these on a real brush. */
#define GAUGE_LOST_MS  300u   /* no new value for this long: faulty */
#define GAUGE_SAME_N   50u    /* a working gauge is never this quiet */
#define GAUGE_MIN      (-150) /* grams. Beyond these it is broken or was never calibrated */
#define GAUGE_MAX      2000
#define SMOOTH         4      /* force follows a quarter of each new value */
#define HOLD_MS        500u   /* a new verdict must last this long */
#define EDGE_GRAMS     15     /* to go back over a limit */
#define ZERO_MS        1000u  /* running in the air at the start: look at the zero again */
#define ZERO_GRAMS     30     /* further off than this isn't drift: the user is pressing already */
#define AIR_PERCENT    115u   /* less load than this, compared with air, is air */
#define TOUCH_PERCENT  125u   /* and more than this is brushing */
#define DIP_MS         150u   /* the pause every 30 s takes 400, so the two feel different */
#define DIP_NEXT_MS    400u   /* the second one starts here */
#define DIP_ALL_MS     1000u
#define DIP_AGAIN_MS   3000u
#define SPAN_MIN       200    /* counts. Less can't be told from noise */
#define SETTLE_MS      700u   /* after the last touch */
#define MEASURE_MS     1500u
#define MEASURE_MIN_N  10u
#define AIR_MS         3000u
#define AIR_MIN_MA     40u
#define AIR_MAX_MA     500u

static int32_t size(int32_t v) { return v < 0 ? -v : v; }

bool calibration_valid(const calibration_t *c)
{
    return c->format == CALIBRATION_FORMAT && c->span > -(1 << 24) && c->span < 1 << 24 && size(c->span) >= SPAN_MIN
        && c->zero > -(1 << 25) && c->zero < 1 << 25 && c->air_ma >= AIR_MIN_MA && c->air_ma <= AIR_MAX_MA;
}

void coach_init(coach_t *c, const calibration_t *cal) 
{
    *c = (coach_t){ .cal = *cal, .zero = cal->zero, .stale_ms = GAUGE_LOST_MS, .dip_ms = DIP_AGAIN_MS };
}

bool coach_gauge_ok(const coach_t *c) { return c->primed && c->stale_ms < GAUGE_LOST_MS && c->same_n < GAUGE_SAME_N; }

static int32_t grams(const coach_t *c, int64_t counts)
{
    if (!c->cal.span) return 0;
    int64_t g = counts * CAL_GRAMS / c->cal.span;
    return g > 100000 ? 100000 : g < -100000 ? -100000 : (int32_t)g;
}

int32_t coach_grams(const coach_t *c) { return grams(c, (int64_t)c->avg - c->zero); }

/* `hold`: the reading can't be trusted now, only that there is one. */
static void listen(coach_t *c, const gauge_t *g, bool hold)
{
    if (!g->ok) { c->stale_ms = GAUGE_LOST_MS; c->primed = false; return; }
    if (c->stale_ms < GAUGE_LOST_MS) c->stale_ms++;
    if (!g->fresh) return;
    if (c->primed && g->counts == c->last_counts) { if (c->same_n < GAUGE_SAME_N) c->same_n++; }
    else c->same_n = 0;
    c->last_counts = g->counts;
    if (!c->primed || c->stale_ms >= GAUGE_LOST_MS) c->avg = g->counts;
    else if (!hold) c->avg = (int32_t)(c->avg + ((int64_t)g->counts - c->avg) / SMOOTH);
    c->primed = true;
    c->stale_ms = 0;
}

static coach_state_t judge(const coach_t *c, const settings_t *s)
{
    if (!coach_gauge_ok(c) || !calibration_valid(&c->cal)) return COACH_NONE;
    int32_t g = coach_grams(c);
    if (g < GAUGE_MIN || g > GAUGE_MAX) return COACH_NONE;
    int32_t least = (int32_t)settings_value(s, SET_LEAST), most = (int32_t)settings_value(s, SET_MOST);
    if (c->state == COACH_HARD) most -= EDGE_GRAMS;
    if (c->state == COACH_LIGHT) least += EDGE_GRAMS;
    if (c->state == COACH_GOOD) least -= EDGE_GRAMS;
    if (g > most) return COACH_HARD; /* a warning doesn't wait for the second check */
    /* In the air. If the gauge feels pressure all the same, one of the two is wrong. */
    if (c->air) return COACH_NONE;
    return g < least ? COACH_LIGHT : COACH_GOOD;
}

static void measure(coach_t *c, int32_t v)
{
    if (!c->n || v < c->low) c->low = v;
    if (!c->n || v > c->high) c->high = v;
    c->sum += v;
    c->n++;
}

static void next(coach_t *c, cal_step_t step)
{
    c->step = step;
    c->wait_ms = c->n = 0;
    c->sum = 0;
}

void coach_cal_cancel(coach_t *c) { next(c, CAL_OFF); }

void coach_cal_push(coach_t *c)
{
    switch (c->step) {
    case CAL_ZERO: next(c, CAL_ZERO_BUSY); break;
    case CAL_LOAD: next(c, CAL_LOAD_BUSY); break;
    case CAL_OFF: case CAL_DONE: case CAL_FAILED:
        if (coach_gauge_ok(c)) next(c, CAL_ZERO);
        break;
    default: break;
    }
}

bool coach_set_air(coach_t *c, uint32_t ma)
{
    calibration_t new = c->cal;
    new.air_ma = ma;
    if (!calibration_valid(&new)) return false;
    c->cal = new;
    return true;
}

static bool calibrate(coach_t *c, const app_t *a, const gauge_t *g, bool moved)
{
    if (c->step == CAL_OFF || c->step == CAL_DONE || c->step == CAL_FAILED) return false;
    /* The motor may only run in the last step. */
    if (!coach_gauge_ok(c) || (c->step != CAL_AIR && a->state == ST_RUN)) { next(c, CAL_FAILED); return false; }

    if (c->step == CAL_AIR) {
        if (a->state != ST_RUN) {
            if (c->n) next(c, CAL_FAILED); /* stopped too early */
            return false;
        }
        if (!app_steady(a)) return false;
        measure(c, a->i_ma);
        if (c->n < AIR_MS) return false;
        c->next.air_ma = (uint32_t)(c->sum / c->n);
        c->next.format = CALIBRATION_FORMAT;
        bool ok = calibration_valid(&c->next);
        if (ok) c->cal = c->next;
        next(c, ok ? CAL_DONE : CAL_FAILED);
        return ok;
    }
    if (c->step != CAL_ZERO_BUSY && c->step != CAL_LOAD_BUSY) return false;

    if (moved) { next(c, c->step); return false; }
    c->wait_ms++;
    if (c->wait_ms > SETTLE_MS && g->fresh) measure(c, g->counts);
    if (c->wait_ms < SETTLE_MS + MEASURE_MS) return false;
    int32_t mean = c->n ? (int32_t)(c->sum / c->n) : 0;
    bool enough = c->n >= MEASURE_MIN_N;
    if (c->step == CAL_ZERO_BUSY) {
        c->next.zero = mean;
        /* How much it moved while nothing should have touched it is judged with the next step. */
        c->next.air_ma = (uint32_t)((int64_t)c->high - c->low > INT32_MAX ? INT32_MAX : c->high - c->low);
        next(c, enough ? CAL_LOAD : CAL_FAILED);
        return false;
    }
    int64_t span = (int64_t)mean - c->next.zero, room = (span < 0 ? -span : span) / 4;
    enough = enough && span > INT32_MIN / 2 && span < INT32_MAX / 2 && room >= SPAN_MIN / 4
          && (int64_t)c->high - c->low <= room && c->next.air_ma <= room;
    c->next.span = enough ? (int32_t)span : 0;
    next(c, enough ? CAL_AIR : CAL_FAILED);
    return false;
}

/* A strain gauge's zero drifts with temperature, so correct it a little at each start, as long as
 * the motor's load says that the brush is still in the air. */
static void find_zero(coach_t *c, const gauge_t *g)
{
    if (!c->air) c->zeroing = false;
    if (!c->zeroing || !coach_gauge_ok(c)) return;
    c->zero_ms++;
    if (g->fresh) { c->zero_sum += g->counts; c->zero_n++; }
    if (c->zero_ms < ZERO_MS || c->zero_n < MEASURE_MIN_N) return;
    int32_t mean = (int32_t)(c->zero_sum / c->zero_n);
    if (size(grams(c, (int64_t)mean - c->cal.zero)) <= ZERO_GRAMS) c->zero = mean;
    c->zeroing = false;
}

/* Two dips are always finished, and never collide with the pause every 30 s. */
static void dips(coach_t *c, const app_t *a, const settings_t *s)
{
    if (a->state != ST_RUN) { c->dip_ms = DIP_AGAIN_MS; return; }
    if (c->dip_ms < DIP_AGAIN_MS) { c->dip_ms++; return; }
    if (c->state == COACH_HARD && settings_value(s, SET_DIPS) && app_steady(a)
        && a->t % CFG_QUADRANT_MS < CFG_QUADRANT_MS - DIP_ALL_MS) c->dip_ms = 0;
}

bool coach_step(coach_t *c, const app_t *a, const settings_t *s, const gauge_t *g, bool moved)
{
    bool dipping = a->state == ST_RUN && a->settle_t;
    listen(c, g, dipping);
    bool changed = calibrate(c, a, g, moved);

    if (a->state != ST_RUN || c->step == CAL_AIR) {
        c->zero = c->cal.zero;
        c->zeroing = true;
        c->zero_ms = c->zero_n = 0;
        c->zero_sum = 0;
    }
    if (a->state != ST_RUN || c->step == CAL_AIR) {
        c->state = c->candidate = COACH_NONE;
        dips(c, a, s);
        c->load_x256 = 0;
        c->air = true;
        return changed;
    }
    if (app_steady(a)) {
        if (!c->load_x256) c->load_x256 = a->i_ma * 256u;
        c->load_x256 += a->i_ma - c->load_x256 / 256u;
        uint32_t limit = c->cal.air_ma * (c->air ? TOUCH_PERCENT : AIR_PERCENT) / 100u;
        c->air = c->load_x256 / 256u < limit;
        find_zero(c, g);
    }
    /* A dip changes both the load and the pressure, so the verdict waits. */
    coach_state_t now = dipping && coach_gauge_ok(c) ? c->state : judge(c, s);
    if (now != c->candidate) { c->candidate = now; c->candidate_ms = 0; }
    /* What can no longer be known goes out at once. */
    bool lost = now == COACH_NONE && !coach_gauge_ok(c);
    if (now != c->state && (lost || ++c->candidate_ms >= HOLD_MS)) c->state = now;
    dips(c, a, s);
    return changed;
}

bool coach_dip(const coach_t *c) { return c->dip_ms < DIP_MS || (c->dip_ms >= DIP_NEXT_MS && c->dip_ms < DIP_NEXT_MS + DIP_MS); }
