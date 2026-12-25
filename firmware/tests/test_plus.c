/* The display version's own parts. */
#include "check.h"
#include "config.h"
#include "readings.h"
#include "sense.h"
#include "settings.h"
#include "sim.h"
#include <stdlib.h>
#include <string.h>

static void readings_survive_conversion(void)
{
    in_t in = { 0 };
    for (uint16_t cell = 2500; cell <= 3900; cell += 7) {
        readings_t r = { .cell_mv = cell, .temp_c = 25, .shunt_uv = 0 };
        readings_to_inputs(&r, &in);
        CHECK(abs(sense_batt_mv(in.vref_code) - cell) <= 2);
        uint16_t zero = in.i_code;
        for (uint32_t ma = 100; ma <= 2000; ma += 100) {
            r.shunt_uv = ma * CFG_SHUNT_MOHM;
            readings_to_inputs(&r, &in);
            CHECK(abs((int)sense_current_ma(in.i_code, zero, cell) - (int)ma) <= 12);
        }
    }
    for (int16_t c = -20; c <= 80; c++) {
        readings_t r = { .cell_mv = 3200, .temp_c = c };
        readings_to_inputs(&r, &in);
        CHECK_EQ(sense_temp_c(in.ntc_code), c);
    }
}

static void bad_readings_stay_bad(void)
{
    in_t in = { 0 };
    readings_to_inputs(&(readings_t){ .cell_mv = 0, .temp_c = TEMP_INVALID, .shunt_uv = UINT32_MAX, .id_mv = 65535 }, &in);
    CHECK_EQ(sense_batt_mv(in.vref_code), 0);
    CHECK_EQ(sense_temp_c(in.ntc_code), TEMP_INVALID);
    CHECK(!cartridge_from_id(in.id_code));
    /* No cartridge: the pin sits near 3.3 V, but the ADC stops somewhere above 2.8 V. */
    for (uint16_t mv = 2700; mv <= 3400; mv += 10) {
        readings_to_inputs(&(readings_t){ .cell_mv = 3200, .id_mv = mv }, &in);
        CHECK(!cartridge_from_id(in.id_code));
    }
    readings_to_inputs(&(readings_t){ .cell_mv = 3200, .id_mv = 1650 }, &in);
    CHECK(cartridge_from_id(in.id_code) == cartridge_from_id(ID_ORALB));
    readings_to_inputs(&(readings_t){ .cell_mv = 3200, .id_mv = 819 }, &in);
    CHECK(cartridge_from_id(in.id_code) == cartridge_from_id(ID_SONIC));
}

static void sensor_temperature(void)
{
    CHECK_EQ(chip_temp_c(25.4f), 25);
    CHECK_EQ(chip_temp_c(49.6f), 50);
    CHECK_EQ(chip_temp_c(-3.4f), -3);
    CHECK_EQ(chip_temp_c(-40.0f), TEMP_INVALID);
    CHECK_EQ(chip_temp_c(120.0f), TEMP_INVALID);
}

static bool watch(charge_watch_t *w, uint16_t mv, uint32_t ms)
{
    while (ms--) charge_watch(w, true, false, mv);
    return w->done;
}

static void full_is_recognised(void)
{
    charge_watch_t w = { 0 };
    CHECK(!watch(&w, 3420, 3 * 3600 * 1000)); /* the long flat part */
    CHECK(!watch(&w, 3600, 600 * 1000));
    CHECK(watch(&w, 3380, 6000));             /* the charger has stopped */
    charge_watch(&w, false, false, 3380);
    CHECK(!w.done);                           /* lifted off: start again */

    CHECK(!watch(&w, 3600, 1700 * 1000));     /* or it stays high */
    CHECK(watch(&w, 3600, 200 * 1000));

    w = (charge_watch_t){ 0 };
    for (int i = 0; i < 20; i++) { watch(&w, 3500, 1000); watch(&w, 3440, 1000); } /* noise */
    CHECK(!w.topped);
    watch(&w, 3600, 6000);
    for (int i = 0; i < 60000; i++) charge_watch(&w, true, true, 3380); /* paused by us, not full */
    CHECK(!w.done);
}

static void settings_are_sane(void)
{
    settings_t s;
    settings_init(&s);
    for (unsigned i = 0; i < SET_COUNT; i++) {
        const setting_def_t *d = &setting_defs[i];
        CHECK(d->standard < d->usable && d->usable <= SET_OPTIONS);
        CHECK(strlen(d->key) <= 15); /* limit of the chip's storage */
        CHECK(strlen(d->name) <= 16);
        for (unsigned o = 0; o < SET_OPTIONS; o++) CHECK(strlen(d->option[o]) <= 16);
        for (unsigned j = 0; j < i; j++) CHECK(strcmp(d->key, setting_defs[j].key) != 0);
    }
    CHECK(!settings_put(&s, SET_COUNT, 0));
    CHECK(!settings_put(&s, SET_SPEED, SET_OPTIONS));
    CHECK(!settings_put(&s, SET_SPEED, 255));
    CHECK_EQ(settings_value(&s, SET_SPEED), LEVELS - 1);
    CHECK(!settings_step(&s, SET_SPEED, 1));
    CHECK(settings_step(&s, SET_SPEED, -1) && settings_step(&s, SET_SPEED, -1));
    CHECK(!settings_step(&s, SET_SPEED, -1));
    CHECK_EQ(settings_value(&s, SET_SPEED), 0);
}

static void when_to_sleep_deeply(void)
{
    settings_t s;
    settings_init(&s);
    CHECK(!settings_deep_sleep(&s, false, 3300) && settings_deep_sleep(&s, false, 3050));
    CHECK(!settings_deep_sleep(&s, true, 3050) && !settings_deep_sleep(&s, false, 0));
    settings_put(&s, SET_DEEP_SLEEP, DEEP_ALWAYS);
    CHECK(settings_deep_sleep(&s, false, 3300) && !settings_deep_sleep(&s, true, 3300));
    settings_put(&s, SET_DEEP_SLEEP, DEEP_NEVER);
    CHECK(!settings_deep_sleep(&s, false, 2900));
}

static uint32_t run_length(sim_t *s)
{
    uint32_t t = s->ms;
    CHECK(sim_until(s, ST_IDLE, 200000));
    CHECK_EQ(s->app.fault, FAULT_NONE);
    return s->ms - t;
}

static void settings_reach_the_motor(void)
{
    static sim_t s;
    uint16_t duty[LEVELS];
    for (unsigned o = 0; o < SET_OPTIONS; o++) {
        settings_t set;
        settings_init(&set);
        settings_put(&set, SET_SPEED, o);
        settings_put(&set, SET_SESSION, o);
        sim_init(&s, WAKE_BUTTON);
        settings_apply(&set, &s.app);
        CHECK(sim_start(&s));
        sim_run(&s, 1000);
        duty[o] = s.out.drive.duty_pm;
        uint32_t want = settings_value(&set, SET_SESSION), got = s.app.t;
        got += run_length(&s);
        CHECK(got >= want && got <= want + 5);
        /* The longest session twice in a row must not trip the guard. */
        sim_press(&s);
        CHECK(sim_until(&s, ST_RUN, 2500));
        run_length(&s);
    }
    CHECK(duty[0] + 50 < duty[1] && duty[1] + 50 < duty[2]);
}

static void changes_while_brushing(void)
{
    static sim_t s;
    sim_init(&s, WAKE_BUTTON);
    CHECK(sim_start(&s));
    uint16_t before = s.out.drive.duty_pm;
    CHECK(app_set_level(&s.app, 0) && app_set_session(&s.app, 60000));
    CHECK(!app_set_level(&s.app, LEVELS) && !app_set_session(&s.app, GUARD_MAX_ON_MS) && !app_set_session(&s.app, 0));
    sim_run(&s, 500);
    CHECK(s.out.drive.duty_pm + 100 < before); /* speed at once */
    while (s.app.t < 70000) sim_step(&s);
    CHECK_EQ(s.app.state, ST_RUN);             /* length only from the next start */
}

/* Every fault must still stop the motor at the lower levels. */
static void jam_stops_at_every_level(void)
{
    static sim_t s;
    for (uint8_t level = 0; level < LEVELS; level++)
        for (int id = 0; id < 2; id++)
            for (int ohm = 800; ohm <= 2000; ohm += 100) {
                sim_init(&s, WAKE_BUTTON);
                s.in.id_code = id ? ID_SONIC : ID_ORALB;
                app_set_level(&s.app, level);
                s.motor_ma = 3200 * 1000.0 / ohm;
                sim_press(&s);
                CHECK(sim_until(&s, ST_FAULT, 1200));
                CHECK_EQ(s.app.fault, FAULT_OVERCURRENT);
            }
}

void test_plus(void)
{
    RUN(readings_survive_conversion);
    RUN(bad_readings_stay_bad);
    RUN(sensor_temperature);
    RUN(full_is_recognised);
    RUN(when_to_sleep_deeply);
    RUN(settings_are_sane);
    RUN(settings_reach_the_motor);
    RUN(changes_while_brushing);
    RUN(jam_stops_at_every_level);
}
