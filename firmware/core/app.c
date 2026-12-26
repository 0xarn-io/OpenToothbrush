#include "app.h"
#include "config.h"
#include "sense.h"
#include <stddef.h>

#define BLINK_MS 250u
#define FAULT_GAP_MS 1000u
#define FAULT_REPEATS 2u
#define ZERO_SAMPLES 16u

static void enter(app_t *a, state_t s) { a->state = s; a->t = 0; }

static void fail(app_t *a, fault_t f) { a->fault = f; a->start_req = false; enter(a, ST_FAULT); }

void app_init(app_t *a, wake_t wake)
{
    *a = (app_t){ .state = ST_BOOT, .wake = wake, .temp_c = TEMP_INVALID,
                  .level = LEVELS - 1u, .next_session_ms = CFG_SESSION_MS, .trim_pm = 1000u };
}

bool app_set_level(app_t *a, uint8_t level)
{
    if (level >= LEVELS) return false;
    a->level = level;
    return true;
}

bool app_set_session(app_t *a, uint32_t ms)
{
    if (ms < CFG_SESSION_MIN_MS || ms > CFG_SESSION_MAX_MS) return false;
    a->next_session_ms = ms;
    return true;
}

bool app_set_trim(app_t *a, uint16_t per_mille)
{
    if (per_mille < CFG_TRIM_MIN || per_mille > CFG_TRIM_MAX) return false;
    a->trim_pm = per_mille;
    return true;
}

void app_set_dip(app_t *a, bool dip) { a->dip = dip; }

bool app_steady(const app_t *a) { return a->state == ST_RUN && a->start_t >= CFG_START_MS && !a->settle_t; }

static void read_sensors(app_t *a, const in_t *in)
{
    if (!in->adc_ready) return;
    if (in->adc_ok) a->sense_lost = 0;
    else if (a->sense_lost < UINT16_MAX) a->sense_lost++;

    if (a->vref_avg == 0) a->vref_avg = in->vref_code * 16u;
    a->vref_avg += in->vref_code - a->vref_avg / 16u;
    a->batt_mv = sense_batt_mv((uint16_t)(a->vref_avg / 16u));
    a->temp_c = sense_temp_c(in->ntc_code);

    if (in->i_fresh) {
        /* The board's filter averages the shunt over whole PWM cycles, and no current
         * passes through the shunt in the off part. Dividing by the duty gives the
         * motor current. At very low duty that would only amplify noise. */
        uint32_t duty = a->duty_pm > CFG_I_DUTY_MIN ? a->duty_pm : CFG_I_DUTY_MIN;
        uint32_t ma = sense_current_ma(in->i_code, a->i_zero, a->batt_mv) * 1000u / duty;
        a->i_ma = ma > UINT16_MAX ? UINT16_MAX : (uint16_t)ma;
        a->i_avg += a->i_ma - a->i_avg / 16u;
    }
}

static fault_t start_check(const app_t *a, const in_t *in)
{
    if (in->guard_trip) return FAULT_INTERNAL;
    if (!in->adc_ready || a->sense_lost || a->batt_mv == 0 || a->temp_c == TEMP_INVALID)
        return FAULT_SENSOR;
    if (a->batt_mv > CFG_BATT_OVER_MV) return FAULT_BATTERY_OVER;
    if (a->batt_mv < CFG_BATT_START_MV) return FAULT_BATTERY_EMPTY;
    if (a->temp_c < CFG_RUN_T_MIN || a->temp_c > CFG_START_T_MAX) return FAULT_TEMPERATURE;
    if (!cartridge_from_id(in->id_code)) return FAULT_CARTRIDGE;
    return FAULT_NONE;
}

static void start(app_t *a, const in_t *in)
{
    fault_t f = start_check(a, in);
    if (f) { fail(a, f); return; }
    a->cart = cartridge_from_id(in->id_code);
    a->low_batt = a->batt_mv < CFG_BATT_LOW_MV;
    a->pressing = false;
    a->session_ms = a->next_session_ms;
    a->ramp = a->start_t = a->dip_pm = a->settle_t = 0;
    a->dip = false;
    a->hard_n = a->stall_t = a->open_t = a->low_t = a->crit_t = a->env_t = 0;
    a->i_avg = 0;
    tune_start(&a->tune, a->cart->sweep_lo_hz, a->cart->sweep_hi_hz, a->cart->freq_hz);
    enter(a, ST_RUN);
}

/* True once `bad` has held for `ms` steps. */
static bool held(uint16_t *n, bool bad, uint16_t ms)
{
    if (!bad) { *n = 0; return false; }
    return ++*n >= ms;
}

static fault_t run_check(app_t *a, const in_t *in)
{
    const cartridge_t *c = a->cart;

    if (in->guard_trip) return FAULT_INTERNAL;
    if (a->sense_lost >= CFG_SENSE_LOST_MS || a->batt_mv == 0) return FAULT_SENSOR;

    bool starting = a->start_t < CFG_START_MS;
    uint16_t hard = starting ? c->i_start_ma : c->i_hard_ma;
    if (in->i_fresh && held(&a->hard_n, a->i_ma > hard, CFG_HARD_OC_SAMPLES))
        return FAULT_OVERCURRENT;
    uint32_t avg = a->i_avg / 16u;
    if (held(&a->stall_t, avg > c->i_stall_ma, starting ? c->start_stall_ms : c->stall_ms)) return FAULT_OVERCURRENT;
    if (held(&a->open_t, a->ramp >= CFG_RAMP_MS && avg < c->i_min_ma, CFG_OPEN_MS))
        return FAULT_MOTOR_OPEN;

    if (held(&a->low_t, a->batt_mv < CFG_BATT_STOP_MV, CFG_BATT_STOP_MS)
        || held(&a->crit_t, a->batt_mv < CFG_BATT_CRIT_MV, CFG_BATT_CRIT_MS))
        return FAULT_BATTERY_EMPTY;

    bool bad_id = cartridge_from_id(in->id_code) != c;
    bool bad_t = a->temp_c == TEMP_INVALID || a->temp_c < CFG_RUN_T_MIN || a->temp_c > CFG_RUN_T_MAX;
    if (held(&a->env_t, bad_id || bad_t, CFG_ENV_BAD_MS))
        return bad_id ? FAULT_CARTRIDGE : a->temp_c == TEMP_INVALID ? FAULT_SENSOR : FAULT_TEMPERATURE;

    if (c->i_press_ma && !a->settle_t) {
        uint32_t limit = a->pressing ? c->i_press_ma * 9u / 10u : c->i_press_ma;
        a->pressing = avg > limit;
    }
    return FAULT_NONE;
}

static void drive(app_t *a, const in_t *in, drive_t *d)
{
    if (a->t >= CFG_QUADRANT_MS && a->t % CFG_QUADRANT_MS < CFG_PAUSE_MS) {
        a->ramp = a->start_t = a->dip_pm = a->settle_t = 0;
        return;
    }
    if (a->start_t < CFG_START_MS) a->start_t++;
    if (a->ramp < CFG_RAMP_MS) a->ramp++;
    else if (a->cart->mode == DRIVE_AC && !a->settle_t) tune_step(&a->tune, in->i_fresh, a->i_ma);

    if (a->dip && a->start_t >= CFG_START_MS) {
        a->dip_pm = a->dip_pm + CFG_DIP_DOWN < CFG_DIP_PM ? (uint16_t)(a->dip_pm + CFG_DIP_DOWN) : CFG_DIP_PM;
        a->settle_t = CFG_DIP_SETTLE_MS;
    } else if (a->dip_pm) {
        a->dip_pm = a->dip_pm > CFG_DIP_UP ? (uint16_t)(a->dip_pm - CFG_DIP_UP) : 0;
    } else if (a->settle_t) {
        a->settle_t--;
    }

    uint32_t boost = a->i_avg / 16u * a->cart->r_comp_mohm / 1000u;
    if (boost > a->cart->boost_max_mv) boost = a->cart->boost_max_mv;
    uint32_t mv = a->cart->motor_mv[a->level];
    if (a->cart->mode == DRIVE_DC) mv = mv * a->trim_pm / 1000u;
    uint32_t duty = (mv + boost) * 1000u / a->batt_mv;
    if (duty > 1000u) duty = 1000u;
    duty = duty * (1000u - a->dip_pm) / 1000u;
    d->mode = a->cart->mode;
    d->duty_pm = (uint16_t)(duty * a->ramp / CFG_RAMP_MS);
    d->half_period_us = d->mode == DRIVE_AC ? (uint16_t)(500000u / a->tune.freq) : 0;
}

static void begin_charge(app_t *a)
{
    a->charge_ms = a->rest_ms = 0;
    a->low_t = 0;
    a->start_req = false; /* lifting it off must not start the motor */
    enter(a, ST_CHARGE);
}

static void charge(app_t *a, const in_t *in, out_t *out)
{
    /* The charger watches temperature too, but it ignores a shorted thermistor
     * and has no timer, so this must be able to stop it by itself. */
    if (!in->adc_ready && a->t < CFG_READY_TIMEOUT_MS) { out->charge_inhibit = false; return; }
    if (held(&a->low_t, a->batt_mv > CFG_CHG_OVER_MV, CFG_CHG_OVER_MS)) {
        fail(a, FAULT_BATTERY_OVER);
        return;
    }
    int16_t band = a->charge_hold ? CFG_T_HYST : 0;
    a->charge_hold = !in->adc_ready || a->sense_lost >= CFG_SENSE_LOST_MS || a->batt_mv == 0
                  || a->temp_c == TEMP_INVALID
                  || a->temp_c < CFG_CHG_T_MIN + band || a->temp_c > CFG_CHG_T_MAX - band;
    out->charge_inhibit = a->charge_hold;

    bool active = in->chg_active && !a->charge_hold;
    bool done = in->chg_done && !in->chg_active;
    if (active) {
        a->rest_ms = 0;
        if (++a->charge_ms >= CFG_CHARGE_MAX_MS) { fail(a, FAULT_CHARGE_TIME); return; }
        out->led_green = a->t % 2000u < 1000u;
    } else {
        a->rest_ms++;
        out->led_green = done;
        out->led_red = !done && a->t % 2000u < 100u;
        /* A hold stays awake longer, so that charging resumes once the cell is back in
         * range, but not for ever, because the controller runs from the cell. */
        uint32_t limit = a->charge_hold ? CFG_HOLD_MAX_MS : done ? CFG_DONE_SHOW_MS : CFG_NOT_CHARGING_MS;
        if (a->rest_ms >= limit) enter(a, ST_SLEEP);
    }
}

static void show_fault(app_t *a, out_t *out)
{
    uint32_t cycle = a->fault * 2u * BLINK_MS + FAULT_GAP_MS;
    uint32_t t = a->t % cycle;
    bool lit = t < a->fault * 2u * BLINK_MS && t % (2u * BLINK_MS) < BLINK_MS;
    /* These end charging: the light repeats for a while, then sleep keeps it cut. */
    bool hold = (a->fault == FAULT_CHARGE_TIME || a->fault == FAULT_BATTERY_OVER) && a->dock.state;
    if (hold && a->t >= CFG_NOT_CHARGING_MS) { enter(a, ST_SLEEP); return; }

    if (hold || a->t < cycle * FAULT_REPEATS) { out->led_red = lit; return; }
    if (a->dock.state) begin_charge(a);
    else enter(a, ST_SLEEP);
}

void app_step(app_t *a, const in_t *in, out_t *out)
{
    /* No charging unless this code is awake and watching. The exception is power
     * on: with a flat cell the charger may be all that keeps the controller alive. */
    bool powering_up = a->wake == WAKE_POWER_ON && (a->state == ST_BOOT || a->state == ST_IDLE);
    *out = (out_t){ .charge_inhibit = !powering_up };
    a->t++;
    read_sensors(a, in);
    debounce(&a->dock, in->dock, CFG_DOCK_MS);
    bool pressed = debounce(&a->button, in->button, a->state == ST_RUN ? CFG_BTN_RUN_MS : CFG_BTN_MS)
                   && a->button.state && !in->hold_off;
    if (in->hold_off) a->start_req = false;

    if (a->dock.state && (a->state == ST_BOOT || a->state == ST_IDLE || a->state == ST_RUN)
        && a->wake != WAKE_WATCHDOG) {
        begin_charge(a);
    }

    switch (a->state) {
    case ST_BOOT:
        if (a->wake == WAKE_WATCHDOG) { a->wake = WAKE_POWER_ON; fail(a, FAULT_INTERNAL); break; }
        a->start_req |= pressed;
        /* Learn the current reading with the motor off. */
        if (in->adc_ready && in->i_fresh) { a->zero_sum += in->i_code; a->zero_n++; }
        if (a->zero_n < ZERO_SAMPLES) {
            if (a->t >= CFG_READY_TIMEOUT_MS) fail(a, FAULT_SENSOR);
            break;
        }
        a->i_zero = (uint16_t)(a->zero_sum / ZERO_SAMPLES);
        if (a->i_zero > CFG_I_ZERO_MAX) fail(a, FAULT_SENSOR);
        else enter(a, ST_IDLE);
        break;

    case ST_IDLE:
        a->start_req |= pressed;
        /* The guard adds up sessions less than GUARD_OFF_RESET_MS apart. Wait if a
         * full session would not fit in what it has left. */
        if (a->start_req && a->on_ms + a->next_session_ms < GUARD_MAX_ON_MS) {
            a->start_req = false;
            start(a, in);
            break;
        }
        if (a->low_batt) out->led_red = a->t % 500u < 250u;
        else if (a->wake == WAKE_POWER_ON) {
            out->led_red = a->t < 250u;
            out->led_green = a->t >= 250u && a->t < 500u;
        }
        if (a->t >= CFG_IDLE_SLEEP_MS && !a->start_req) enter(a, ST_SLEEP);
        break;

    case ST_RUN: {
        a->wake = WAKE_BUTTON;
        fault_t f = run_check(a, in);
        if (f) { fail(a, f); break; }
        if (pressed || in->hold_off || a->t >= a->session_ms) { enter(a, ST_IDLE); break; }
        drive(a, in, &out->drive);
        out->led_red = a->pressing || (a->low_batt && a->t % 1000u < 500u);
        out->led_green = !out->led_red;
        break;
    }

    case ST_CHARGE:
        if (!a->dock.state) { a->wake = WAKE_DOCK; enter(a, ST_IDLE); }
        else charge(a, in, out);
        break;

    case ST_FAULT: show_fault(a, out); break;
    case ST_SLEEP: out->sleep = true; break;
    }

    /* Whatever happened above, the motor is off with dock power present. */
    if (in->dock || a->state != ST_RUN) out->drive = (drive_t){ 0 };

    a->duty_pm = out->drive.duty_pm;
    if (out->drive.mode != DRIVE_OFF) { a->on_ms++; a->off_ms = 0; }
    else if (a->off_ms < GUARD_OFF_RESET_MS + 100u) a->off_ms++;
    else a->on_ms = 0;
}
