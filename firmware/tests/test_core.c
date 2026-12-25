#include "bridge.h"
#include "cartridge.h"
#include "check.h"
#include "config.h"
#include "debounce.h"
#include "guard.h"
#include "hall.h"
#include "sense.h"
#include "sim.h"
#include "tune.h"
#include <stdlib.h>

static void temperature_matches_formula(void)
{
    for (int c = -20; c <= 80; c++) {
        int got = sense_temp_c(sim_ntc_code(c));
        if (abs(got - c) > 1) printf("  at %d C got %d\n", c, got);
        CHECK(abs(got - c) <= 1);
    }
    CHECK_EQ(sense_temp_c(4095), TEMP_INVALID); /* open */
    CHECK_EQ(sense_temp_c(0), TEMP_INVALID);    /* short */
}

static void battery_voltage(void)
{
    CHECK_EQ(sense_batt_mv(1536), 3199);
    CHECK_EQ(sense_batt_mv(0), 0);
    CHECK_EQ(sense_batt_mv(5000), 0);
}

static void current_scaling(void)
{
    /* 500 mA through 0.1 ohm is 50 mV, or 64 codes at 3.2 V. */
    uint16_t ma = sense_current_ma(64 + 5, 5, 3200);
    CHECK(ma >= 490 && ma <= 510);
    CHECK_EQ(sense_current_ma(3, 5, 3200), 0);
    CHECK(sense_current_ma(4095, 0, 6500) > 30000); /* no overflow */
}

static void cartridge_ids(void)
{
    const cartridge_t *o = cartridge_from_id(ID_ORALB), *s = cartridge_from_id(ID_SONIC);
    CHECK(o && o->mode == DRIVE_DC);
    CHECK(s && s->mode == DRIVE_AC && s->freq_hz == 260);
    CHECK(!cartridge_from_id(4095)); /* nothing fitted */
    CHECK(!cartridge_from_id(0));    /* shorted */
    CHECK(!cartridge_from_id(3143)); /* reserved */
    CHECK(!cartridge_from_id(1500));
}

static void bridge_values(void)
{
    bridge_t b = bridge_compute(0, false, 1200, 48);
    CHECK(b.in1 == 0 && b.in2 == 0);
    b = bridge_compute(1000, false, 1200, 48);
    CHECK(b.in1 == 1200 && b.in2 == 0 && b.sample == 48);
    b = bridge_compute(1000, true, 1200, 48);
    CHECK(b.in1 == 0 && b.in2 == 1200);
    b = bridge_compute(250, false, 1200, 48);
    CHECK(b.in1 == 1200 && b.in2 == 900 && b.sample == 948);
    b = bridge_compute(60000, false, 1200, 48);
    CHECK(b.in1 == 1200 && b.in2 == 0);
    for (unsigned d = 1; d <= 1000; d++) {
        b = bridge_compute((uint16_t)d, d & 1, 1200, 48);
        unsigned hi = b.in1 > b.in2 ? b.in1 : b.in2, lo = b.in1 + b.in2 - hi;
        CHECK(hi == 1200 && lo <= 1200 && b.sample >= lo && b.sample < 1200);
    }
}

static void debounce_filters(void)
{
    debounce_t d = { 0 };
    for (int i = 0; i < 200; i++) CHECK(!debounce(&d, i % 20 < 10, 30));
    int edges = 0;
    for (int i = 0; i < 100; i++) edges += debounce(&d, true, 30);
    CHECK(edges == 1 && d.state);
}

static void guard_limits(void)
{
    guard_t g = { 0 };
    uint32_t n = 0;
    do guard_checkin(&g); while (guard_tick(&g, true) && ++n < 1000000);
    CHECK_EQ(n, GUARD_MAX_ON_MS);
    for (int i = 0; i < 10000; i++) { guard_checkin(&g); CHECK(!guard_tick(&g, false)); } /* latched */

    g = (guard_t){ 0 }; /* pauses must not extend the limit */
    n = 0;
    do guard_checkin(&g); while (guard_tick(&g, n % 5000 >= 1000) && ++n < 1000000);
    CHECK(n < GUARD_MAX_ON_MS * 5 / 4 + 5000);

    g = (guard_t){ 0 }; /* a hung main loop */
    n = 0;
    while (guard_tick(&g, true) && ++n < 1000000) { }
    CHECK_EQ(n, GUARD_MAIN_TIMEOUT_MS);
}

static uint16_t tune_run(double res, double depth)
{
    tune_t t;
    tune_start(&t, 220, 360, 260);
    int n = 0;
    while (!t.done && ++n < 10000) {
        double x = (t.freq - res) / 25.0;
        tune_step(&t, n % 8 != 0, (uint16_t)(400 * (1 - depth / (1 + x * x)) + n % 7 - 3));
    }
    CHECK(t.done && n < 1500);
    return t.freq;
}

static void tune_finds_dip(void)
{
    CHECK(abs(tune_run(300, 0.4) - 300) <= 10);
    CHECK(abs(tune_run(245, 0.4) - 245) <= 10);
    CHECK_EQ(tune_run(300, 0.02), 260); /* too shallow */
    CHECK_EQ(tune_run(500, 0.4), 260);  /* outside the range */
    tune_t t;
    tune_start(&t, 0, 0, 260);
    CHECK(t.done && t.freq == 260);
}

#define LONG_PRESS 200u /* 10 s at 20 samples a second */

/* Any rest level the parts can give, both magnet directions, with noise. */
static void hall_learns_and_detects(void)
{
    for (int rising = 0; rising < 2; rising++)
        for (int rest = 1800; rest <= 2300; rest += 50)
            for (int press = 24; press <= 60; press += 12) {
                hall_t h = { 0 };
                int sign = rising ? 1 : -1, n = 0, presses = 0;
                bool last = false;
                for (int round = 0; round < 5; round++)
                    for (int i = 0; i < 100; i++) {
                        bool finger = i >= 60 && i < 66; /* 0.3 s */
                        int noise = (n++ * 7) % 5 - 2;
                        bool p = hall_update(&h, (uint16_t)(rest + sign * (finger ? press : 0) + noise), rising != 0, LONG_PRESS);
                        if (p) CHECK(i >= 61 && i <= 68);
                        presses += p && !last;
                        last = p;
                    }
                CHECK_EQ(presses, 5);
            }
}

static void hall_ignores_drift_and_spikes(void)
{
    hall_t h = { 0 };
    for (int i = 0; i < 20000; i++) /* 100 codes over 17 minutes */
        CHECK(!hall_update(&h, (uint16_t)(2000 + i / 200), true, LONG_PRESS));
    for (int i = 0; i < 1000; i++)
        CHECK(!hall_update(&h, i % 20 ? 2100 : 2200, true, LONG_PRESS));
}

static void hall_recovers(void)
{
    hall_t h = { 0 };
    int on = 0;
    for (int i = 0; i < 1000; i++) on += hall_update(&h, i < 50 ? 2000 : 2040, true, LONG_PRESS);
    CHECK_EQ(on, LONG_PRESS - 1); /* a stuck button lets go once */
    for (int i = 0; i < 100; i++) CHECK(!hall_update(&h, 2000, true, LONG_PRESS));
    for (int i = 0; i < 3; i++) on = hall_update(&h, 2040, true, LONG_PRESS);
    CHECK(on);

    h = (hall_t){ 0 }; /* powered up with a finger on it */
    for (int i = 0; i < 10; i++) hall_update(&h, 2040, true, LONG_PRESS);
    for (int i = 0; i < 40; i++) CHECK(!hall_update(&h, 2000, true, LONG_PRESS));
    for (int i = 0; i < 3; i++) on = hall_update(&h, 2040, true, LONG_PRESS);
    CHECK(on);
}

void test_core(void)
{
    RUN(temperature_matches_formula);
    RUN(battery_voltage);
    RUN(current_scaling);
    RUN(cartridge_ids);
    RUN(bridge_values);
    RUN(debounce_filters);
    RUN(guard_limits);
    RUN(hall_learns_and_detects);
    RUN(hall_ignores_drift_and_spikes);
    RUN(hall_recovers);
    RUN(tune_finds_dip);
}
