/* Random inputs, with rules that must hold on every step. */
#include "check.h"
#include "config.h"
#include "sim.h"

static uint32_t rng = 12345;
static uint32_t rnd(uint32_t n)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng % n;
}

static void safety_rules_hold(void)
{
    static const uint16_t ids[] = { ID_ORALB, ID_ORALB, ID_ORALB, ID_SONIC, 0, 4095, 3143 };
    uint32_t bad = 0, runs = 0, motor = 0;
    for (int session = 0; session < 600; session++) {
        sim_t s;
        sim_init(&s, (wake_t)rnd(4));
        s.in.id_code = ids[rnd(7)];
        uint32_t since_stop = 0, on = 0;
        for (int i = 0; i < 40000 && !s.out.sleep; i++) {
            if (rnd(400) == 0) s.in.button = !s.in.button;
            if (rnd(20000) == 0) s.in.dock = !s.in.dock;
            if (rnd(20000) == 0) s.in.chg_active = !s.in.chg_active;
            if (rnd(20000) == 0) s.in.id_code = ids[rnd(7)];
            if (rnd(20000) == 0) s.temp_c = (int)rnd(100) - 20;
            if (rnd(20000) == 0) s.cell_mv = 2300 + rnd(1900);
            if (rnd(20000) == 0) s.motor_ma = rnd(3000);
            if (rnd(50000) == 0) s.adc_dead = !s.adc_dead;
            sim_step(&s);

            bool moving = s.out.drive.mode != DRIVE_OFF;
            since_stop = moving ? 0 : since_stop + 1;
            on = since_stop > GUARD_OFF_RESET_MS ? 0 : on + moving;
            motor += moving;
            bad += moving && s.in.dock;
            bad += moving && s.app.state != ST_RUN;
            bad += moving && s.app.cart == 0;
            bad += moving && s.out.sleep;
            bad += moving && s.app.wake == WAKE_WATCHDOG;
            bad += s.out.drive.duty_pm > 1000;
            bad += !moving && s.out.drive.duty_pm != 0;
            bad += s.out.drive.mode == DRIVE_AC && s.out.drive.half_period_us < 1000;
            bad += on > GUARD_MAX_ON_MS;
            bad += moving && !s.out.charge_inhibit;
            bad += !s.out.charge_inhibit && s.app.state != ST_CHARGE && s.app.wake != WAKE_POWER_ON;
            bad += !s.out.charge_inhibit && s.in.adc_ready && s.app.temp_c > CFG_CHG_T_MAX && s.app.state == ST_CHARGE;
        }
        runs += s.starts;
    }
    CHECK_EQ(bad, 0);
    CHECK(runs > 200 && motor > 100000); /* the test did exercise the motor */
}

void test_fuzz(void) { RUN(safety_rules_hold); }
