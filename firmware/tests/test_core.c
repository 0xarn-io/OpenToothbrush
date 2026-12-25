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
    /* 500 mA through 0.080 ohm is 40 mV, or 51 codes at 3.2 V. */
    uint16_t ma = sense_current_ma(51 + 5, 5, 3200);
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

    /* 1k, 3.3k, 5.6k, 10k, 18k, 33k and 68k. With parts 3 % off, only A and B run. */
    static const double kohm[] = { 1, 3.3, 5.6, 10, 18, 33, 68 };
    for (int i = 0; i < 7; i++)
        for (int pc = 97; pc <= 103; pc++) {
            double r = kohm[i] * pc / 100;
            const cartridge_t *c = cartridge_from_id((uint16_t)(4095 * r / (r + 10)));
            CHECK(c == (i == 3 ? o : i == 1 ? s : NULL));
        }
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

static uint16_t tune_range(uint16_t lo, uint16_t hi, uint16_t fallback, double res, double depth)
{
    tune_t t;
    tune_start(&t, lo, hi, fallback);
    int n = 0;
    while (!t.done && ++n < 10000) {
        double x = (t.freq - res) / 25.0;
        tune_step(&t, n % 8 != 0, (uint16_t)(400 * (1 - depth / (1 + x * x)) + n % 7 - 3));
    }
    CHECK(t.done && n < 1500);
    return t.freq;
}

static uint16_t tune_run(double res, double depth) { return tune_range(220, 360, 260, res, depth); }

static void tune_finds_dip(void)
{
    /* the ends of the range kept open for other brands */
    CHECK(abs(tune_range(90, 200, 145, 110, 0.4) - 110) <= 10);
    CHECK(abs(tune_range(300, 400, 350, 380, 0.4) - 380) <= 10);
    CHECK(abs(tune_run(300, 0.4) - 300) <= 10);
    CHECK(abs(tune_run(245, 0.4) - 245) <= 10);
    CHECK_EQ(tune_run(300, 0.02), 260); /* too shallow */
    CHECK_EQ(tune_run(500, 0.4), 260);  /* outside the range */
    tune_t t;
    tune_start(&t, 0, 0, 260);
    CHECK(t.done && t.freq == 260);
}

/* Any resting level the parts can give, both magnet directions, with noise, at the
 * sample rates used asleep and awake. */
static void hall_learns_and_detects(void)
{
    static const uint16_t rates[] = { 50, 24, 6 };
    for (int r = 0; r < 3; r++)
        for (int rising = 0; rising < 2; rising++)
            for (int rest = 700; rest <= 1400; rest += 100)
                for (int press = 82; press <= 300; press += 72) {
                    hall_t h = { 0 };
                    int ms = rates[r], sign = rising ? 1 : -1, n = 0, presses = 0;
                    bool last = false;
                    for (int t = 0; t < 25000; t += ms) {
                        int phase = t % 5000;
                        int finger = phase < 3000 ? 0 : phase < 3100 ? phase - 3000 : phase < 3300 ? 100 : 0;
                        int noise = (n++ * 7) % 13 - 6;
                        bool p = hall_update(&h, (uint16_t)(rest + sign * press * finger / 100 + noise), rising != 0, (uint16_t)ms);
                        if (p) CHECK(phase >= 3000 && phase <= 3300 + 3 * ms);
                        presses += p && !last;
                        last = p;
                    }
                    CHECK_EQ(presses, 5);
                }
}

static void hall_ignores_drift_and_spikes(void)
{
    hall_t h = { 0 };
    for (int i = 0; i < 20000; i++) /* 200 mV over 17 minutes */
        CHECK(!hall_update(&h, (uint16_t)(1000 + i / 100), true, 50));
    for (int i = 0; i < 1000; i++)
        CHECK(!hall_update(&h, i % 20 ? 1200 : 1500, true, 50));
}

/* The motor pulls the cell down 300 mV, at the worst moment: between the supply
 * reading and the button reading. The sensor's own output doesn't change. */
static void hall_ignores_supply_sag(void)
{
    hall_t h = { 0 };
    for (int i = 0; i < 2000; i++) {
        int cell_ref = i / 100 % 2 ? 3000 : 3300;
        int cell_hall = (i + 1) / 100 % 2 ? 3000 : 3300;
        uint16_t vref = (uint16_t)(1200L * 4095 / cell_ref), code = (uint16_t)(1020L * 4095 / cell_hall);
        CHECK(!hall_update(&h, sense_mv(code, vref), true, 24));
    }
}

static void hall_recovers(void)
{
    hall_t h = { 0 };
    int on = 0;
    for (int i = 0; i < 1000; i++) on += hall_update(&h, i < 50 ? 1000 : 1200, true, 50);
    CHECK(on > 190 && on <= 200); /* a stuck button lets go once, after 10 s */
    for (int i = 0; i < 100; i++) CHECK(!hall_update(&h, 1000, true, 50));
    for (int i = 0; i < 3; i++) on = hall_update(&h, 1200, true, 50);
    CHECK(on);

    h = (hall_t){ 0 }; /* powered up with a finger on it */
    for (int i = 0; i < 10; i++) hall_update(&h, 1200, true, 50);
    for (int i = 0; i < 40; i++) CHECK(!hall_update(&h, 1000, true, 50));
    for (int i = 0; i < 3; i++) on = hall_update(&h, 1200, true, 50);
    CHECK(on);
}

/* 0 V, 1.3, 2.1 and 3.0 V at a 5 V receiver, over cell voltage and 5 % error. */
static void charger_levels(void)
{
    static const struct { int mv; charger_t s; } level[] = {
        { 0, CHG_NONE }, { 1320, CHG_ACTIVE }, { 2140, CHG_DONE }, { 3000, CHG_IDLE } };
    for (int cell = 2300; cell <= 3650; cell += 50)
        for (int i = 0; i < 4; i++)
            for (int pc = 95; pc <= 105; pc += 5) {
                int mv = level[i].mv * pc / 100;
                uint16_t vref = (uint16_t)(1200L * 4095 / cell);
                if (mv > cell) mv = cell;
                if (level[i].s == CHG_IDLE && cell < 2650) continue; /* reads as full below this */
                CHECK_EQ(sense_charger(sense_mv((uint16_t)((long)mv * 4095 / cell), vref)), level[i].s);
            }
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
    RUN(hall_ignores_supply_sag);
    RUN(hall_recovers);
    RUN(charger_levels);
    RUN(tune_finds_dip);
}
