#include "check.h"
#include "config.h"
#include "sim.h"

static sim_t s;

static void full_session(void)
{
    sim_init(&s, WAKE_BUTTON);
    sim_press(&s);
    CHECK_EQ(s.app.state, ST_RUN);
    uint32_t t0 = s.ms - s.app.t;
    CHECK(sim_until(&s, ST_IDLE, 200000));
    CHECK(s.ms - t0 >= CFG_SESSION_MS && s.ms - t0 <= CFG_SESSION_MS + 5);
    CHECK_EQ(s.starts, 4); /* three pauses cut the session into four */
    CHECK_EQ(s.app.fault, FAULT_NONE);
    CHECK(sim_until(&s, ST_SLEEP, CFG_IDLE_SLEEP_MS + 5));
    sim_step(&s);
    CHECK(s.out.sleep && !s.out.led_green && !s.out.led_red);
}

static void quadrant_pause_times(void)
{
    sim_init(&s, WAKE_BUTTON);
    sim_press(&s);
    while (s.app.state == ST_RUN) {
        uint32_t t = s.app.t;
        bool pause = t >= CFG_QUADRANT_MS && t % CFG_QUADRANT_MS < CFG_PAUSE_MS;
        CHECK((s.out.drive.mode == DRIVE_OFF) == pause);
        sim_step(&s);
    }
}

static void soft_start(void)
{
    sim_init(&s, WAKE_BUTTON);
    sim_press(&s);
    uint16_t last = 0;
    sim_until(&s, ST_RUN, 100);
    while (s.app.ramp < CFG_RAMP_MS) {
        sim_step(&s);
        CHECK(s.out.drive.duty_pm + 2 >= last && s.out.drive.duty_pm <= last + 5 + (last == 0 ? 1000 : 0));
        last = s.out.drive.duty_pm;
    }
    CHECK(last > 740 && last < 810); /* about 2500 mV from a 3.3 V cell under load */
}

/* Steady speed of cartridge A's motor from the seller's figures: 2171 rpm per
 * volt left after the winding, driver and shunt, 2.07 ohm together. */
static double head_hz_r(double cell_mv, double load_ma, double ohm)
{
    sim_init(&s, WAKE_BUTTON);
    s.cell_mv = cell_mv;
    CHECK(sim_start(&s));
    double ma = 0;
    for (int i = 0; i < 1000; i++) { /* hold the load current, whatever the duty */
        s.motor_ma = load_ma * 1000.0 / s.out.drive.duty_pm;
        sim_step(&s);
        ma = s.app.i_avg / 16.0;
    }
    CHECK_EQ(s.app.state, ST_RUN);
    return (s.out.drive.duty_pm / 1000.0 * s.app.batt_mv - ma * ohm) * 2.171 / 60.0;
}
static double head_hz(double cell_mv, double load_ma) { return head_hz_r(cell_mv, load_ma, 2.07); }

static void head_speed_holds(void)
{
    double ref = head_hz(3300, 200);
    CHECK(ref > 67 && ref < 73);
    CHECK(head_hz(3050, 200) > ref - 1.5 && head_hz(3550, 200) < ref + 1.5);
    CHECK(head_hz(3300, 400) > 66);
    /* A motor with the least resistance we expect must not speed up under load. */
    CHECK(head_hz_r(3300, 600, 1.65) <= head_hz_r(3300, 200, 1.65) + 0.2);
    CHECK(head_hz(3300, 500) > 63); /* the bottom of the target range */
}

static void boost_is_limited(void)
{
    sim_init(&s, WAKE_BUTTON);
    CHECK(sim_start(&s));
    s.motor_ma = 1100; /* just under the stall limit at this duty */
    sim_run(&s, 250);
    CHECK((uint32_t)s.out.drive.duty_pm * s.app.batt_mv / 1000u <= 3165);
}

static void press_stops(void)
{
    sim_init(&s, WAKE_BUTTON);
    CHECK(sim_start(&s));
    sim_press(&s);
    CHECK_EQ(s.app.state, ST_IDLE);
    CHECK_EQ(s.out.drive.mode, DRIVE_OFF);
}

static void short_glitch_ignored(void)
{
    sim_init(&s, WAKE_BUTTON);
    s.in.button = true; sim_run(&s, 20); s.in.button = false;
    sim_run(&s, 1000);
    CHECK_EQ(s.starts, 0);
    CHECK(sim_until(&s, ST_SLEEP, 3000));

    sim_init(&s, WAKE_BUTTON);
    CHECK(sim_start(&s));
    s.in.button = true; sim_run(&s, 60); s.in.button = false; sim_run(&s, 100);
    CHECK_EQ(s.app.state, ST_RUN);
}

static void back_to_back_sessions(void)
{
    sim_init(&s, WAKE_BUTTON);
    sim_press(&s);
    for (int i = 0; i < 4; i++) { /* press again soon after each full session */
        CHECK(sim_until(&s, ST_IDLE, 125000));
        sim_run(&s, 100 + 500u * i);
        sim_press(&s);
        CHECK(sim_until(&s, ST_RUN, 2500));
    }
    CHECK(sim_until(&s, ST_SLEEP, 130000));
    CHECK_EQ(s.app.fault, FAULT_NONE);

    sim_init(&s, WAKE_BUTTON); /* stopping early and restarting is immediate */
    CHECK(sim_start(&s));
    sim_run(&s, 5000);
    sim_press(&s);
    CHECK_EQ(s.app.state, ST_IDLE);
    sim_press(&s);
    CHECK_EQ(s.app.state, ST_RUN);
}

static void hot_handle_must_cool(void)
{
    sim_init(&s, WAKE_BUTTON); CHECK(sim_start(&s));
    s.temp_c = 49; sim_run(&s, 1000); CHECK_EQ(s.app.state, ST_RUN);
    s.temp_c = 52; CHECK(sim_until(&s, ST_FAULT, 200));
    CHECK_EQ(s.app.fault, FAULT_TEMPERATURE);
    sim_init(&s, WAKE_BUTTON); s.temp_c = 47; sim_press(&s);
    CHECK_EQ(s.app.fault, FAULT_TEMPERATURE);
    sim_init(&s, WAKE_BUTTON); s.temp_c = 42; CHECK(sim_start(&s));
}

static void press_while_docking_is_forgotten(void)
{
    sim_init(&s, WAKE_BUTTON);
    s.in.button = s.in.dock = true;
    CHECK(sim_until(&s, ST_CHARGE, 200));
    sim_run(&s, 200);
    s.in.dock = false;
    CHECK(sim_until(&s, ST_SLEEP, 3000));
    CHECK_EQ(s.motor_ms, 0);
}

static void stuck_button_runs_once(void)
{
    sim_init(&s, WAKE_BUTTON);
    s.in.button = true;
    CHECK(sim_until(&s, ST_RUN, 200));
    CHECK(sim_until(&s, ST_SLEEP, 200000));
    sim_run(&s, 10000);
    CHECK_EQ(s.app.state, ST_SLEEP);
}

static void refuse(fault_t f)
{
    sim_press(&s);
    CHECK(sim_until(&s, ST_FAULT, 100));
    CHECK_EQ(s.app.fault, f);
    CHECK_EQ(s.motor_ms, 0);
    CHECK(sim_until(&s, ST_SLEEP, 20000));
}

static void refuses_to_start(void)
{
    sim_init(&s, WAKE_BUTTON); s.in.id_code = 4095; refuse(FAULT_CARTRIDGE);
    sim_init(&s, WAKE_BUTTON); s.in.id_code = 0; refuse(FAULT_CARTRIDGE);
    sim_init(&s, WAKE_BUTTON); s.cell_mv = 2900; refuse(FAULT_BATTERY_EMPTY);
    sim_init(&s, WAKE_BUTTON); s.cell_mv = 4150; refuse(FAULT_BATTERY_OVER);
    sim_init(&s, WAKE_BUTTON); s.temp_c = 65; refuse(FAULT_TEMPERATURE);
    sim_init(&s, WAKE_BUTTON); s.temp_c = -8; refuse(FAULT_TEMPERATURE);
    sim_init(&s, WAKE_BUTTON); s.adc_dead = true; refuse(FAULT_SENSOR);
}

/* The fault must appear within `ms`, with the motor off in that same step. */
static void expect_stop(fault_t f, uint32_t ms)
{
    CHECK(sim_until(&s, ST_FAULT, ms));
    CHECK_EQ(s.app.fault, f);
    CHECK_EQ(s.out.drive.mode, DRIVE_OFF);
    uint32_t m = s.motor_ms;
    sim_until(&s, ST_SLEEP, 20000);
    CHECK_EQ(s.motor_ms, m);
}

/* A jammed motor of 0.8 to 2.4 ohm, driver included, with the driver limiting the current across its
 * whole tolerance. Jammed while running, and before the start. */
static void stops_when_driver_limits(void)
{
    for (int cell = 3000; cell <= 3400; cell += 100)
        for (int limit = 2000; limit <= 3000; limit += 200)
            for (int ohm = 800; ohm <= 2400; ohm += 100) {
                sim_init(&s, WAKE_BUTTON);
                s.cell_mv = cell; s.limit_ma = limit;
                CHECK(sim_start(&s));
                s.motor_ma = cell * 1000.0 / ohm;
                expect_stop(FAULT_OVERCURRENT, 400);

                sim_init(&s, WAKE_BUTTON);
                s.cell_mv = cell; s.limit_ma = limit;
                s.motor_ma = cell * 1000.0 / ohm;
                sim_run(&s, 100);
                sim_press(&s);
                expect_stop(FAULT_OVERCURRENT, 1000);
            }
}

/* Hold the motor at this current, whatever the duty. */
static void at_ma(double ma, uint32_t ms)
{
    while (ms--) {
        if (s.out.drive.duty_pm) s.motor_ma = ma * 1000.0 / s.out.drive.duty_pm;
        sim_step(&s);
    }
}

/* The slotted rocker's burst is allowed for a short time after a start or a pause. */
static void start_burst_allowed(void)
{
    sim_init(&s, WAKE_BUTTON);
    sim_press(&s);
    at_ma(400, 300); at_ma(1350, 80); at_ma(500, 1000);
    CHECK_EQ(s.app.state, ST_RUN);

    while (s.app.t < CFG_QUADRANT_MS + CFG_PAUSE_MS) at_ma(400, 1);
    at_ma(400, 450); at_ma(1350, 80); at_ma(500, 1000);
    CHECK_EQ(s.app.state, ST_RUN);
    at_ma(1350, 20); /* the same burst later is a jam */
    CHECK_EQ(s.app.fault, FAULT_OVERCURRENT);

    sim_init(&s, WAKE_BUTTON); /* above the start limit */
    sim_press(&s);
    at_ma(400, 300); at_ma(1650, 20);
    CHECK_EQ(s.app.fault, FAULT_OVERCURRENT);

    sim_init(&s, WAKE_BUTTON); /* a jam below the start limit */
    sim_press(&s);
    at_ma(1350, 420);
    CHECK_EQ(s.app.fault, FAULT_OVERCURRENT);

    sim_init(&s, WAKE_BUTTON); /* other cartridges get no allowance */
    s.in.id_code = ID_SONIC;
    sim_press(&s);
    at_ma(400, 300); at_ma(1350, 20);
    CHECK_EQ(s.app.fault, FAULT_OVERCURRENT);
}

static void stops_on_faults(void)
{
#define BEGIN() do { sim_init(&s, WAKE_BUTTON); CHECK(sim_start(&s)); } while (0)
    BEGIN(); s.motor_ma = 2500; expect_stop(FAULT_OVERCURRENT, 15);    /* short */
    BEGIN(); s.motor_ma = 1500; expect_stop(FAULT_OVERCURRENT, 400);   /* stall */
    BEGIN(); s.motor_ma = 0; expect_stop(FAULT_MOTOR_OPEN, 700);
    BEGIN(); s.temp_c = 60; expect_stop(FAULT_TEMPERATURE, 110);
    BEGIN(); s.cell_mv = 2800; expect_stop(FAULT_BATTERY_EMPTY, 600);
    BEGIN(); s.cell_mv = 2200; expect_stop(FAULT_BATTERY_EMPTY, 150);
    BEGIN(); s.in.id_code = 4095; expect_stop(FAULT_CARTRIDGE, 110);
    BEGIN(); s.in.id_code = ID_SONIC; expect_stop(FAULT_CARTRIDGE, 110);
    BEGIN(); s.adc_dead = true; s.in.adc_ready = true;
    for (int i = 0; i < 30; i++) { s.in.adc_ok = false; app_step(&s.app, &s.in, &s.out); if (i == 0) s.in.adc_ready = true; }
    CHECK_EQ(s.app.fault, FAULT_SENSOR);
}

static void current_offset_learned(void)
{
    sim_init(&s, WAKE_BUTTON);
    CHECK(sim_start(&s));
    CHECK_EQ(s.app.i_zero, 5);
    sim_run(&s, 200);
    CHECK(s.app.i_avg / 16u > 270 && s.app.i_avg / 16u < 310); /* 400 mA x 73 % duty */
}

static void brief_spikes_tolerated(void)
{
    sim_init(&s, WAKE_BUTTON);
    CHECK(sim_start(&s));
    for (int i = 0; i < 50; i++) {
        s.motor_ma = 2500; sim_run(&s, 1);
        s.motor_ma = 400; sim_run(&s, 100);
    }
    CHECK_EQ(s.app.state, ST_RUN);
}

static void low_battery_warns_but_runs(void)
{
    sim_init(&s, WAKE_BUTTON); s.cell_mv = 3100;
    CHECK(sim_start(&s));
    bool red = false;
    for (int i = 0; i < 1000; i++) { sim_step(&s); red |= s.out.led_red; }
    CHECK(red);
}

static void dock_locks_motor_out(void)
{
    sim_init(&s, WAKE_BUTTON);
    CHECK(sim_start(&s));
    s.in.dock = true;
    sim_step(&s);
    CHECK_EQ(s.out.drive.mode, DRIVE_OFF); /* at once, before filtering */
    CHECK(sim_until(&s, ST_CHARGE, CFG_DOCK_MS + 2));
    uint32_t m = s.motor_ms;
    sim_press(&s); sim_press(&s);
    CHECK_EQ(s.app.state, ST_CHARGE);
    CHECK_EQ(s.motor_ms, m);
    s.in.dock = false;
    CHECK(sim_until(&s, ST_SLEEP, 3000)); /* lifting it off doesn't start it */
    CHECK_EQ(s.motor_ms, m);
}

static void charge_cycle(void)
{
    sim_init(&s, WAKE_DOCK);
    s.in.dock = s.in.chg_active = true;
    CHECK(sim_until(&s, ST_CHARGE, 200));
    sim_run(&s, 1000);
    CHECK(!s.out.charge_inhibit);
    s.temp_c = 50; sim_run(&s, 5); CHECK(s.out.charge_inhibit);
    s.temp_c = 42; sim_run(&s, 5); CHECK(s.out.charge_inhibit); /* hysteresis */
    sim_run(&s, CFG_NOT_CHARGING_MS + 100);
    CHECK(s.app.state == ST_CHARGE && s.out.charge_inhibit);    /* stays awake to resume */
    s.temp_c = 38; sim_run(&s, 5); CHECK(!s.out.charge_inhibit);
    s.temp_c = -1; sim_run(&s, 5); CHECK(s.out.charge_inhibit);
    s.temp_c = 25; sim_run(&s, 5);
    s.in.chg_active = false; s.in.chg_done = true;
    sim_run(&s, 10);
    CHECK(s.out.led_green && !s.out.led_red);
    CHECK(!s.out.charge_inhibit);
    CHECK(sim_until(&s, ST_SLEEP, CFG_DONE_SHOW_MS + 10));
    sim_step(&s);
    CHECK(s.out.charge_inhibit); /* no unwatched top-up */
}

static void charge_sensor_faults(void)
{
#define CHARGING() do { sim_init(&s, WAKE_DOCK); s.in.dock = s.in.chg_active = true; \
        CHECK(sim_until(&s, ST_CHARGE, 200)); sim_run(&s, 500); CHECK(!s.out.charge_inhibit); } while (0)
    CHARGING(); s.temp_c = -80; sim_run(&s, 5); CHECK(s.out.charge_inhibit); /* thermistor open */
    CHARGING(); s.temp_c = 250; sim_run(&s, 5); CHECK(s.out.charge_inhibit); /* thermistor shorted */
    CHARGING(); s.adc_dead = true; sim_run(&s, 5); CHECK(s.out.charge_inhibit);
    CHARGING(); s.cell_mv = 3850;
    CHECK(sim_until(&s, ST_FAULT, CFG_CHG_OVER_MS + 100));
    sim_run(&s, 60000);
    CHECK(s.app.fault == FAULT_BATTERY_OVER && s.app.state == ST_FAULT && s.out.charge_inhibit);
}

static void flat_cell_can_wake_up(void)
{
    sim_init(&s, WAKE_POWER_ON); /* cutting the charger here would cut our own supply */
    s.cell_mv = 2200;
    s.in.dock = s.in.chg_active = true;
    for (int i = 0; i < 2000; i++) { sim_step(&s); CHECK(!s.out.charge_inhibit); }
}

static void charge_timeout(void)
{
    sim_init(&s, WAKE_DOCK);
    s.in.dock = s.in.chg_active = true;
    CHECK(sim_until(&s, ST_FAULT, CFG_CHARGE_MAX_MS + 1000));
    CHECK_EQ(s.app.fault, FAULT_CHARGE_TIME);
    sim_run(&s, 100000);
    CHECK(s.app.state == ST_FAULT && s.out.charge_inhibit);
    CHECK(sim_until(&s, ST_SLEEP, CFG_NOT_CHARGING_MS));
    sim_step(&s);
    CHECK(s.out.sleep && s.out.charge_inhibit);
}

static void hot_dock_gives_up(void)
{
    sim_init(&s, WAKE_DOCK);
    s.in.dock = s.in.chg_active = true;
    s.temp_c = 50;
    CHECK(sim_until(&s, ST_SLEEP, CFG_HOLD_MAX_MS + 1000));
    sim_step(&s);
    CHECK(s.out.charge_inhibit);
}

static void empty_cell_can_charge(void)
{
    sim_init(&s, WAKE_BUTTON); s.cell_mv = 2700;
    sim_press(&s);
    CHECK_EQ(s.app.fault, FAULT_BATTERY_EMPTY);
    s.in.dock = s.in.chg_active = true;
    CHECK(sim_until(&s, ST_CHARGE, 10000));
    sim_step(&s);
    CHECK(!s.out.charge_inhibit);
}

static void watchdog_reset_never_restarts_motor(void)
{
    sim_init(&s, WAKE_WATCHDOG);
    s.in.button = true;
    CHECK(sim_until(&s, ST_SLEEP, 30000));
    CHECK_EQ(s.app.fault, FAULT_INTERNAL);
    CHECK_EQ(s.motor_ms, 0);
}

static void sonic_drive(void)
{
    sim_init(&s, WAKE_BUTTON); s.in.id_code = ID_SONIC;
    CHECK(sim_start(&s));
    CHECK_EQ(s.out.drive.mode, DRIVE_AC);
    CHECK_EQ(s.out.drive.half_period_us, 1923); /* 260 Hz */
}

static void fault_blinks_its_number(void)
{
    sim_init(&s, WAKE_BUTTON); s.in.id_code = 4095;
    s.in.button = true;
    int blinks = 0; bool last = false;
    for (int i = 0; i < 20000 && s.app.state != ST_SLEEP; i++) {
        sim_step(&s);
        if (s.out.led_red && !last) blinks++;
        last = s.out.led_red;
    }
    CHECK_EQ(blinks, 2 * FAULT_CARTRIDGE);
}

void test_app(void)
{
    RUN(full_session);
    RUN(quadrant_pause_times);
    RUN(soft_start);
    RUN(head_speed_holds);
    RUN(boost_is_limited);
    RUN(press_stops);
    RUN(short_glitch_ignored);
    RUN(back_to_back_sessions);
    RUN(hot_handle_must_cool);
    RUN(press_while_docking_is_forgotten);
    RUN(stuck_button_runs_once);
    RUN(refuses_to_start);
    RUN(stops_when_driver_limits);
    RUN(start_burst_allowed);
    RUN(stops_on_faults);
    RUN(current_offset_learned);
    RUN(brief_spikes_tolerated);
    RUN(low_battery_warns_but_runs);
    RUN(dock_locks_motor_out);
    RUN(charge_cycle);
    RUN(charge_sensor_faults);
    RUN(flat_cell_can_wake_up);
    RUN(charge_timeout);
    RUN(hot_dock_gives_up);
    RUN(empty_cell_can_charge);
    RUN(watchdog_reset_never_restarts_motor);
    RUN(sonic_drive);
    RUN(fault_blinks_its_number);
}
