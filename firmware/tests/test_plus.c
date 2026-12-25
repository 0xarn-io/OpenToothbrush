/* The display version's own parts. */
#include "check.h"
#include "config.h"
#include "buttons.h"
#include "config.h"
#include "sim.h"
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

/* The board's direction pin, with 1 % resistors, a slightly wrong supply and a noisy reading. */
static buttons_t btn;
static int btn_events[5];
static double pin_mv(unsigned held, double off)
{
    static const double r[] = { 0.03, 5.1, 12, 22 }; /* up, down, left, right; contacts 30 ohm */
    double g = 0;
    for (int i = 0; i < 4; i++) if (held & 1u << i) g += 1.0 / (r[i] * (1 + off));
    double mv = g > 0 ? 3300 * (1 + off) / (1 + 100 * (1 - off) * g) : 950;
    return mv > 950 ? 950 : mv; /* the end of the range */
}
static void btn_hold(bool ok, unsigned held, int ms)
{
    static const double offs[] = { -0.01, 0, 0.01 };
    double mv = pin_mv(held, offs[rand() % 3]);
    while (ms--) btn_events[buttons_update(&btn, ok, (uint16_t)(mv + rand() % 11))]++;
}
static void btn_begin(bool ok)
{
    buttons_init(&btn, ok);
    btn_hold(ok, 0, 100);
    memset(btn_events, 0, sizeof btn_events);
}
static int btn_total(void) { return btn_events[1] + btn_events[2] + btn_events[3] + btn_events[4]; }

static void each_direction_counts_once(void)
{
    btn_begin(false);
    for (int n = 1; n <= 200; n++)
        for (int d = 0; d < 4; d++) {
            for (int i = 0; i < 6; i++) { btn_hold(false, 1u << d, 2); btn_hold(false, 0, 1); } /* bounces */
            btn_hold(false, 1u << d, 60);
            CHECK(btn.active && !btn.ok);
            for (int i = 0; i < 6; i++) { btn_hold(false, 0, 2); btn_hold(false, 1u << d, 1); }
            btn_hold(false, 0, 40);
            CHECK(!btn.active);
            CHECK_EQ(btn_events[DIR_UP + d], n);
        }
    CHECK_EQ(btn_total(), 800);
    for (int off = -1; off <= 1; off++) /* low enough to wake the chip: a quarter of its supply */
        for (int d = 0; d < 4; d++) CHECK(pin_mv(1u << d, off / 100.0) < 825);
}

static void two_buttons_at_once(void)
{
    for (int d = 0; d < 4; d++)
        for (int e = 0; e < 4; e++) {
            if (d == e) continue;
            btn_begin(false);
            btn_hold(false, 1u << d, 50);
            btn_hold(false, 1u << d | 1u << e, 50);
            btn_hold(false, 1u << d, 50);
            CHECK(btn_events[DIR_UP + d] >= 1 && btn_total() <= 3);
            btn_hold(false, 0, 50);
            btn_hold(false, 1u << e, 50);
            CHECK(btn_events[DIR_UP + e] >= 1);
        }
}

static void ok_comes_first(void)
{
    /* A press is seen at once, whatever the other pin says. */
    for (unsigned held = 0; held < 16; held++) {
        btn_begin(false);
        btn_hold(true, held, 1);
        CHECK(btn.ok);
        btn_hold(true, held, 500);
        CHECK(btn.ok && btn.active);
        btn_hold(false, held, 500); /* let go of OK first */
        CHECK(!btn.ok);
        CHECK_EQ(btn_total(), 0);
        btn_hold(false, 0, 50);
        btn_hold(false, 1, 50);
        CHECK_EQ(btn_events[DIR_UP], 1);
    }
}

static void stuck_buttons(void)
{
    /* Held down at power-on is not a press. */
    btn_begin(true);
    btn_hold(true, 0, 3000);
    CHECK(!btn.ok && !btn.active);
    btn_hold(false, 0, 210);
    btn_hold(true, 0, 1);
    CHECK(btn.ok);
    /* Stuck later: ignored, so that the brush can sleep, until it is released. */
    btn_hold(true, 0, 11000);
    CHECK(!btn.ok && !btn.active && btn.ok_stuck);
    btn_hold(false, 0, 5); /* bouncing */
    btn_hold(true, 0, 1);
    CHECK(!btn.ok);
    btn_hold(false, 0, 100); /* a wet contact flickers */
    btn_hold(true, 0, 1);
    CHECK(!btn.ok);
    btn_hold(false, 0, 210);
    btn_hold(true, 0, 1);
    CHECK(btn.ok);
    /* A stuck direction doesn't disturb OK. */
    btn_begin(false);
    btn_hold(false, 4, 11000);
    CHECK(btn.dirs_stuck && !btn.active);
    CHECK_EQ(btn_total(), 1);
    btn_hold(true, 4, 1);
    CHECK(btn.ok);
    btn_hold(false, 0, 50);
    CHECK(!btn.dirs_stuck);
    btn_hold(false, 2, 50);
    CHECK_EQ(btn_events[DIR_DOWN], 1);
}

/* The buttons together with core/. */
static sim_t brush;
static uint32_t on_ms, off_ms, most_on_ms;
static void brush_hold(bool ok, unsigned held, uint32_t ms)
{
    while (ms--) {
        bool was = btn.ok;
        buttons_update(&btn, ok, (uint16_t)pin_mv(held, 0));
        /* Asleep, a press starts core/ again, as the chip layer does. */
        if (brush.out.sleep && btn.ok && !was) app_init(&brush.app, WAKE_BUTTON);
        brush.in.button = btn.ok;
        sim_step(&brush);
        if (brush.out.drive.mode != DRIVE_OFF) { on_ms++; off_ms = 0; }
        else if (++off_ms >= GUARD_OFF_RESET_MS) on_ms = 0;
        if (on_ms > most_on_ms) most_on_ms = on_ms;
    }
}
static void brush_begin(void)
{
    btn_begin(false);
    sim_init(&brush, WAKE_BUTTON);
    brush.ignore_sleep = true;
    on_ms = off_ms = most_on_ms = 0;
}

static void held_ok_runs_once(void)
{
    /* Held down for good, with or without stuck directions: one session, then nothing. */
    for (unsigned held = 0; held < 16; held += 5) {
        brush_begin();
        brush_hold(true, held, 1000);
        CHECK_EQ(brush.app.state, ST_RUN);
        brush_hold(true, held, 200000);
        CHECK(brush.app.state != ST_RUN && !btn.active);
        uint32_t ran = brush.motor_ms;
        CHECK(ran > 100000 && ran <= GUARD_MAX_ON_MS);
        brush_hold(true, held, 600000);
        CHECK_EQ(brush.motor_ms, ran);
    }
    /* The press that stops the motor, held for good. */
    brush_begin();
    brush_hold(true, 0, 150);
    brush_hold(false, 0, 5000);
    CHECK_EQ(brush.app.state, ST_RUN);
    brush_hold(true, 0, 200);
    uint32_t ran = brush.motor_ms;
    brush_hold(true, 0, 600000);
    CHECK_EQ(brush.motor_ms, ran);
    /* Still held when core/ starts again, because of the dock. */
    btn_begin(false);
    btn_hold(true, 0, 500);
    buttons_ok_done(&btn);
    sim_init(&brush, WAKE_DOCK);
    brush.ignore_sleep = true;
    brush_hold(true, 0, 60000);
    CHECK_EQ(brush.motor_ms, 0);
    brush_hold(false, 0, 300);
    buttons_ok_done(&btn); /* nothing is held: the next press counts */
    brush_hold(true, 0, 150);
    brush_hold(false, 0, 1000);
    CHECK_EQ(brush.app.state, ST_RUN);
}

static void stuck_direction_leaves_ok_alone(void)
{
    for (unsigned held = 1; held < 16; held++) {
        brush_begin();
        brush_hold(false, held, 15000);
        CHECK(!btn.active);
        brush_hold(true, held, 150);
        brush_hold(false, held, 3000);
        CHECK_EQ(brush.app.state, ST_RUN);
        brush_hold(true, held, 150);
        brush_hold(false, held, 100);
        CHECK(brush.app.state != ST_RUN);
    }
}

static void motor_limit_holds(void)
{
    brush_begin();
    for (int i = 0; i < 20000; i++)
        brush_hold(rand() % 3 == 0, rand() % 2 ? 0 : (unsigned)rand() % 16, 1 + (uint32_t)rand() % (i % 50 ? 300 : 15000));
    CHECK(brush.starts > 10);
    CHECK(most_on_ms <= GUARD_MAX_ON_MS);
}

void test_plus(void)
{
    RUN(readings_survive_conversion);
    RUN(bad_readings_stay_bad);
    RUN(sensor_temperature);
    RUN(full_is_recognised);
    RUN(each_direction_counts_once);
    RUN(two_buttons_at_once);
    RUN(ok_comes_first);
    RUN(stuck_buttons);
    RUN(held_ok_runs_once);
    RUN(stuck_direction_leaves_ok_alone);
    RUN(motor_limit_holds);
    RUN(when_to_sleep_deeply);
    RUN(settings_are_sane);
    RUN(settings_reach_the_motor);
    RUN(changes_while_brushing);
    RUN(jam_stops_at_every_level);
}
