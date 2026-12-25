#include "sim.h"
#include "config.h"
#include <math.h>

uint16_t sim_ntc_code(double c)
{
    double r = 10000.0 * exp(3950.0 * (1.0 / (c + 273.15) - 1.0 / 298.15));
    return (uint16_t)(4095.0 * r / (r + 10000.0) + 0.5);
}

void sim_init(sim_t *s, wake_t wake)
{
    *s = (sim_t){ .cell_mv = 3300, .cell_mohm = 150, .temp_c = 25, .motor_ma = 400, .limit_ma = 2000 };
    s->in.id_code = ID_ORALB;
    app_init(&s->app, wake);
}

void sim_step(sim_t *s)
{
    drive_t d = s->out.drive;
    double ma = s->motor_ma * d.duty_pm / 1000.0;
    if (d.mode == DRIVE_AC && s->resonance_hz > 0) {
        double x = (500000.0 / d.half_period_us - s->resonance_hz) / 25.0;
        ma *= 1.0 - 0.4 / (1.0 + x * x);
    }
    double driven = d.duty_pm / 1000.0;
    if (ma > s->limit_ma) {
        /* The driver adds pauses of its own, which the firmware can't see. */
        driven *= s->limit_ma / ma;
        ma = s->limit_ma;
    }
    double mv = s->cell_mv - ma * s->cell_mohm / 1000.0;
    s->ms++;
    s->in.adc_ready = s->ms > 20 && !s->adc_dead;
    s->in.adc_ok = !s->adc_dead;
    s->in.i_fresh = s->ms % 8 != 0;
    /* the shunt sees the motor current only for the driven part of each cycle */
    s->in.i_code = (uint16_t)(5 + ma * driven * CFG_SHUNT_MOHM / 1000.0 / mv * 4095.0);
    s->in.vref_code = (uint16_t)(1200.0 * 4095.0 / mv);
    s->in.ntc_code = sim_ntc_code(s->temp_c);

    bool was = d.mode != DRIVE_OFF;
    guard_checkin(&s->guard);
    app_step(&s->app, &s->in, &s->out);
    bool on = s->out.drive.mode != DRIVE_OFF;
    s->in.guard_trip = !guard_tick(&s->guard, on);
    if (on) s->motor_ms++;
    if (on && !was) s->starts++;
}

void sim_run(sim_t *s, uint32_t ms) { while (ms--) sim_step(s); }

void sim_press(sim_t *s)
{
    s->in.button = true;
    sim_run(s, 150);
    s->in.button = false;
    sim_run(s, 100);
}

bool sim_until(sim_t *s, state_t st, uint32_t max_ms)
{
    while (max_ms-- && s->app.state != st) sim_step(s);
    return s->app.state == st;
}

bool sim_start(sim_t *s)
{
    sim_press(s);
    sim_run(s, CFG_RAMP_MS);
    return s->app.state == ST_RUN;
}
