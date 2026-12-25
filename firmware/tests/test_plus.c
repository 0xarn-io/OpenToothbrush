/* The display version's own parts. */
#include "check.h"
#include "config.h"
#include "joystick.h"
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
    CHECK_EQ(tmag_temp_c(17508), 25);
    CHECK_EQ(tmag_temp_c(17508 + 58 * 25), 50);
    CHECK_EQ(tmag_temp_c(17508 - 58 * 25), 0);
    CHECK_EQ(tmag_temp_c(0), TEMP_INVALID); /* a dead bus reads all zeros or all ones */
    CHECK_EQ(tmag_temp_c(0xFFFF), TEMP_INVALID);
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
        CHECK(d->standard < SET_OPTIONS);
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

/* Field in 0.01 mT, with some noise, sampled every 10 ms for `ms`. */
static joystick_t joy;
static int joy_events[5];
static void joy_field(int x, int y, int z, int ms)
{
    for (; ms > 0; ms -= 10) {
        int n = rand() % 9 - 4;
        joy_events[joystick_update(&joy, (int16_t)((x + n) * 41 / 5), (int16_t)((y - n) * 41 / 5),
                                   (int16_t)((z + n) * 41 / 5), 10)]++;
    }
}
static void joy_rest(int x, int y, int z)
{
    memset(&joy, 0, sizeof joy);
    joy_field(x, y, z, 2000);
    memset(joy_events, 0, sizeof joy_events);
}

static void joystick_moves(void)
{
    static const int rest[] = { 1250, 1450, 1700 }, side[] = { 160, 190, 220 }, in[] = { 2000, 2350, 2700 };
    for (int i = 0; i < 3; i++)
        for (int flip = -1; flip <= 1; flip += 2)
            for (int off = -200; off <= 200; off += 100) { /* sensor or magnet out of place */
                int z = rest[i] * flip, zs = z - 50 * flip;
                joy_rest(off, -off, z);
                for (int n = 1; n <= 20; n++) {
                    joy_field(off, -off + side[i], zs, 300); joy_field(off, -off, z, 200);
                    joy_field(off, -off - side[i], zs, 300); joy_field(off, -off, z, 200);
                    joy_field(off - side[i], -off, zs, 300); joy_field(off, -off, z, 200);
                    joy_field(off + side[i], -off, zs, 300); joy_field(off, -off, z, 200);
                    CHECK(!joy.press.pressed);
                    for (int d = JOY_UP; d <= JOY_RIGHT; d++) CHECK_EQ(joy_events[d], n);
                }
                joy_field(off + 60, -off, in[i] * flip, 200);
                CHECK(joy.press.pressed);
                joy_field(off, -off, z, 100);
                CHECK(!joy.press.pressed);
                CHECK_EQ(joy_events[JOY_UP] + joy_events[JOY_DOWN] + joy_events[JOY_LEFT] + joy_events[JOY_RIGHT], 80);
            }
}

static void joystick_drift_and_jam(void)
{
    joy_rest(0, 0, 1450);
    for (int i = 0; i <= 300; i++) joy_field(i, -i, 1450 + i, 1000); /* 3 mT over five minutes */
    CHECK_EQ(joy_events[JOY_NONE], 301 * 100);
    CHECK(!joy.press.pressed);
    joy_field(300, -100, 1750, 11000); /* stuck to one side: becomes the new rest */
    CHECK_EQ(joy.dir, JOY_NONE);
    joy_field(300, -100, 2700, 11000); /* stuck in */
    CHECK(!joy.press.pressed);
}

/* The sensor compares by itself while the chip sleeps. */
static void joystick_wakes(void)
{
    uint8_t l[3];
    memset(&joy, 0, sizeof joy);
    CHECK(!joystick_wake_levels(&joy, l));
    for (int z = 1250; z <= 1700; z += 50) {
        joy_rest(40, -30, -z);
        CHECK(joystick_wake_levels(&joy, l));
        CHECK(l[2] * 3125 / 100 > z + 200);         /* not at rest */
        CHECK(l[2] * 3125 / 100 < z * 160 / 100);   /* but on a press */
        CHECK(l[0] * 3125 / 100 > 90 && l[0] * 3125 / 100 < 180);
        CHECK(joystick_woke_by_press(&joy, (int16_t)(-z * 160 / 100 * 41 / 5)));
        CHECK(!joystick_woke_by_press(&joy, (int16_t)(-z * 41 / 5)));
    }
}

/* Woken from deep sleep, with only what the sensor still knows. */
static void joystick_after_deep_sleep(void)
{
    uint8_t l[3];
    for (int z = 1250; z <= 1700; z += 25)
        for (int off = -100; off <= 100; off += 50) {
            joy_rest(off, 0, z);
            CHECK(joystick_wake_levels(&joy, l));
            /* by a press */
            int in = z * 160 / 100;
            joystick_restore(&joy, l, (int16_t)(off * 41 / 5), 0);
            CHECK(joystick_woke_by_press(&joy, (int16_t)(in * 41 / 5)));
            CHECK(!joystick_woke_by_press(&joy, (int16_t)(z * 41 / 5)));
            memset(joy_events, 0, sizeof joy_events);
            joy_field(off, 0, in, 50);
            CHECK(joy.press.pressed);
            joy_field(off, 0, z, 100);
            CHECK(!joy.press.pressed);
            CHECK_EQ(joy_events[JOY_UP] + joy_events[JOY_DOWN] + joy_events[JOY_LEFT] + joy_events[JOY_RIGHT], 0);
        }
    /* by a push to one side, still held */
    joy_rest(0, 0, 1450);
    joystick_wake_levels(&joy, l);
    joystick_restore(&joy, l, 180 * 41 / 5, 0);
    memset(joy_events, 0, sizeof joy_events);
    joy_field(180, 0, 1400, 100);
    joy_field(0, 0, 1450, 100);
    CHECK_EQ(joy_events[JOY_UP], 1);
    CHECK_EQ(joy_events[JOY_DOWN], 0);
}

/* Directions on the board, whichever way up the magnet is fitted. */
static void joystick_directions(void)
{
    for (int flip = -1; flip <= 1; flip += 2) {
        joy_rest(0, 0, 1450 * flip);
        joy_field(180 * flip, 0, 1400 * flip, 100);
        CHECK_EQ(joy.dir, JOY_UP);
        joy_field(-180 * flip, 0, 1400 * flip, 100);
        CHECK_EQ(joy.dir, JOY_DOWN);
        joy_field(0, 180 * flip, 1400 * flip, 100);
        CHECK_EQ(joy.dir, JOY_RIGHT);
        joy_field(0, -180 * flip, 1400 * flip, 100);
        CHECK_EQ(joy.dir, JOY_LEFT);
    }
}

void test_plus(void)
{
    RUN(readings_survive_conversion);
    RUN(bad_readings_stay_bad);
    RUN(sensor_temperature);
    RUN(full_is_recognised);
    RUN(joystick_moves);
    RUN(joystick_drift_and_jam);
    RUN(joystick_wakes);
    RUN(joystick_after_deep_sleep);
    RUN(joystick_directions);
    RUN(when_to_sleep_deeply);
    RUN(settings_are_sane);
    RUN(settings_reach_the_motor);
    RUN(changes_while_brushing);
    RUN(jam_stops_at_every_level);
}
