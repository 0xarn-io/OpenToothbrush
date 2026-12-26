/* Brushing feedback: from a strain gauge to the motor's dips, with the whole toothbrush running. */
#include "check.h"
#include "coach.h"
#include "config.h"
#include "sim.h"
#include <stdlib.h>

static sim_t s;
static settings_t set;
static coach_t c;
static gauge_t gauge;
static int saves;

/* A gauge with an odd zero and scale, sampled every 25 ms. */
static double grams, per_gram, noise;
static int32_t zero;
enum { WORKS, MISSING, FROZEN, SILENT } trouble;

static void one(bool moved)
{
    app_set_dip(&s.app, coach_dip(&c));
    sim_step(&s);
    gauge.ok = trouble != MISSING;
    gauge.fresh = trouble != MISSING && trouble != SILENT && s.ms % 25 == 0;
    if (gauge.fresh && trouble != FROZEN)
        gauge.counts = (int32_t)(zero + (grams + noise * (rand() % 201 - 100) / 100.0) * per_gram);
    saves += coach_step(&c, &s.app, &set, &gauge, moved);
    if (s.app.state != ST_RUN) CHECK_EQ(c.state, COACH_NONE);
}
static void wait(int ms) { while (ms--) one(false); }
static void press(void) { s.in.button = true; wait(150); s.in.button = false; wait(50); }

#define AIR_MA 250.0   /* sim.c scales this with the drive */
static void in_air(void) { grams = 0; s.motor_ma = AIR_MA; }
static void on_teeth(double g) { grams = g; s.motor_ma = AIR_MA * 1.8; }

static void begin(const calibration_t *cal)
{
    settings_init(&set);
    sim_init(&s, WAKE_BUTTON);
    coach_init(&c, cal);
    gauge = (gauge_t){ 0 };
    zero = -123456; per_gram = -21.5; noise = 4;
    trouble = WORKS;
    saves = 0;
    in_air();
    wait(1000);
}
static void start(void)
{
    if (s.app.state == ST_SLEEP) app_init(&s.app, WAKE_BUTTON);
    press();
    for (int i = 0; i < 500 && s.app.state != ST_RUN; i++) one(false);
    CHECK_EQ(s.app.state, ST_RUN);
}

/* The whole calibration, as the user does it. */
static calibration_t calibrated(void)
{
    begin(&(calibration_t){ 0 });
    coach_cal_push(&c);
    CHECK_EQ(c.step, CAL_ZERO);
    wait(5000);
    CHECK_EQ(c.step, CAL_ZERO);
    coach_cal_push(&c);
    for (int i = 0; i < 300; i++) one(true);
    wait(2300);
    CHECK_EQ(c.step, CAL_LOAD);
    grams = CAL_GRAMS;
    wait(500);
    coach_cal_push(&c);
    wait(2300);
    CHECK_EQ(c.step, CAL_AIR);
    in_air();
    start();
    CHECK_EQ(saves, 0);
    wait(5000);
    CHECK_EQ(c.step, CAL_DONE);
    CHECK_EQ(saves, 1);
    CHECK(calibration_valid(&c.cal));
    return c.cal;
}

static void calibration_finds_the_scale(void)
{
    calibration_t k = calibrated();
    CHECK(labs((long)(k.span - per_gram * CAL_GRAMS)) < 60);
    CHECK(labs((long)(k.zero - zero)) < 60);
    CHECK_EQ(c.state, COACH_NONE); /* still in the air */
    on_teeth(150);
    wait(2000);
    CHECK_EQ(c.state, COACH_GOOD);
}

static void verdicts(void)
{
    calibration_t k = calibrated();
    static const struct { int g; coach_state_t want; } at[] = {
        { 20, COACH_LIGHT }, { 60, COACH_LIGHT }, { 110, COACH_GOOD }, { 220, COACH_GOOD }, { 275, COACH_HARD }, { 500, COACH_HARD },
    };
    for (unsigned i = 0; i < sizeof at / sizeof at[0]; i++) {
        begin(&k);
        start();
        on_teeth(at[i].g);
        wait(2500);
        for (int j = 0; j < 40000; j++) { /* also through the pause at 30 s, without flicker */
            one(false);
            CHECK_EQ(c.state, at[i].want);
        }
    }
    /* The limits are the user's. */
    begin(&k);
    settings_put(&set, SET_MOST, 0);
    start();
    on_teeth(190);
    wait(2500);
    CHECK_EQ(c.state, COACH_HARD);
}

/* Never "good" without good reasons. */
static void nothing_is_claimed_without_proof(void)
{
    calibration_t k = calibrated();
    for (int t = MISSING; t <= SILENT; t++) {
        begin(&k);
        start();
        on_teeth(150);
        wait(2500);
        CHECK_EQ(c.state, COACH_GOOD);
        trouble = t;
        wait(t == FROZEN ? 1700 : 400);
        CHECK_EQ(c.state, COACH_NONE);
        wait(5000);
        CHECK_EQ(c.state, COACH_NONE);
        trouble = WORKS; /* and it comes back */
        wait(1000);
        CHECK_EQ(c.state, COACH_GOOD);
    }
    /* never calibrated, or nonsense in storage */
    calibration_t bad[] = { { 0 }, k, k, k, k };
    bad[1].format = 9; bad[2].span = 3; bad[3].air_ma = 0; bad[4].span = INT32_MIN;
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        begin(&bad[i]);
        start();
        on_teeth(150);
        for (int j = 0; j < 5000; j++) { one(false); CHECK_EQ(c.state, COACH_NONE); }
    }
    /* The zero has drifted: the gauge feels 150 g in the air, but the motor doesn't. */
    begin(&k);
    zero += (int32_t)(150 * per_gram);
    start();
    for (int j = 0; j < 8000; j++) { one(false); CHECK_EQ(c.state, COACH_NONE); }
    /* Far out of range */
    begin(&k);
    start();
    on_teeth(1e6);
    for (int j = 0; j < 3000; j++) { one(false); CHECK(c.state != COACH_GOOD); }
    CHECK_EQ(c.state, COACH_NONE);
}

static void zero_is_corrected_at_the_start(void)
{
    calibration_t k = calibrated();
    begin(&k);
    zero += (int32_t)(25 * per_gram); /* it has got colder since */
    start();
    wait(2500);
    on_teeth(240);
    wait(2500);
    CHECK_EQ(c.state, COACH_GOOD);
    /* For this session only: small steps must not add up over the weeks. */
    CHECK_EQ(c.cal.zero, k.zero);
    /* Pressing from the first moment is not a new zero. */
    begin(&k);
    start();
    on_teeth(240);
    wait(3000);
    CHECK_EQ(c.zero, k.zero);
    begin(&k);
    grams = 100; /* and the motor hasn't noticed */
    start();
    wait(3000);
    CHECK_EQ(c.zero, k.zero);
}

static void calibration_refuses_bad_values(void)
{
    calibration_t k = calibrated();
    /* nothing on the scale */
    begin(&k);
    coach_cal_push(&c); coach_cal_push(&c); wait(2300);
    CHECK_EQ(c.step, CAL_LOAD);
    coach_cal_push(&c); wait(2300);
    CHECK_EQ(c.step, CAL_FAILED);
    /* an unsteady hand */
    begin(&k);
    coach_cal_push(&c); coach_cal_push(&c); wait(2300);
    noise = 80; grams = 200;
    coach_cal_push(&c); wait(2300);
    CHECK_EQ(c.step, CAL_FAILED);
    /* the motor started too early, or stopped too early */
    begin(&k);
    coach_cal_push(&c);
    start();
    CHECK_EQ(c.step, CAL_FAILED);
    begin(&k);
    coach_cal_push(&c); coach_cal_push(&c); wait(2300);
    grams = 200;
    coach_cal_push(&c); wait(2300);
    CHECK_EQ(c.step, CAL_AIR);
    start();
    wait(1500);
    press();
    CHECK_EQ(c.step, CAL_FAILED);
    /* no gauge: doesn't even begin */
    begin(&k);
    trouble = MISSING;
    wait(10);
    coach_cal_push(&c);
    CHECK_EQ(c.step, CAL_OFF);
    /* the old calibration stays all the while */
    CHECK_EQ(saves, 0);
    CHECK_EQ(c.cal.span, k.span);
    /* A new motor changes only the current in the air. */
    CHECK(coach_set_air(&c, 300) && c.cal.air_ma == 300 && c.cal.span == k.span && c.cal.zero == k.zero);
    CHECK(!coach_set_air(&c, 5000) && c.cal.air_ma == 300);
    coach_init(&c, &(calibration_t){ 0 });
    CHECK(!coach_set_air(&c, 300));
}

/* Dips are felt as a slower motor. The pressure reading changes with them, which must not matter. */
static int dips_seen;       /* times the drive went down */
static uint32_t dip_at[200];
static void brush_hard(double g, int ms)
{
    static bool low;
    dips_seen = 0;
    uint16_t full = s.app.duty_pm;
    while (ms--) {
        double part = full ? (double)s.app.duty_pm / full : 1;
        on_teeth(s.app.dip_pm ? g * 0.3 + 0.7 * g * (part < 1 ? part : 1) - 60 : g);
        one(false);
        if (s.app.state != ST_RUN) return;
        bool now = s.app.dip_pm >= CFG_DIP_PM / 2;
        if (now && !low && dips_seen < 200) dip_at[dips_seen++] = s.app.t;
        low = now;
        if (s.app.dip_pm == CFG_DIP_PM) CHECK(s.out.drive.duty_pm * 100 < full * 80);
        if (s.app.dip_pm) CHECK(labs((long)coach_grams(&c) - (long)g) < 15); /* the last good reading */
        /* Slower, but never off, except in the pause every 30 s. */
        if (s.app.t % CFG_QUADRANT_MS > CFG_PAUSE_MS + CFG_RAMP_MS) CHECK(s.out.drive.duty_pm * 2 > full);
        CHECK(!s.guard.tripped);
    }
}

static void pressing_too_hard_dips_the_motor(void)
{
    calibration_t k = calibrated();
    begin(&k);
    start();
    on_teeth(400);
    wait(2300);
    CHECK_EQ(c.state, COACH_HARD);
    brush_hard(400, 85000);
    CHECK_EQ(s.app.state, ST_RUN);
    /* Pairs, 0.4 s apart, at most every 3 s, far from the pause. */
    CHECK(dips_seen > 40 && dips_seen % 2 == 0);
    for (int i = 0; i + 1 < dips_seen; i += 2) {
        CHECK_EQ(dip_at[i + 1] - dip_at[i], 400);
        CHECK(dip_at[i] % CFG_QUADRANT_MS > CFG_PAUSE_MS + CFG_START_MS && dip_at[i + 1] % CFG_QUADRANT_MS < CFG_QUADRANT_MS - 250);
        if (i) CHECK(dip_at[i] - dip_at[i - 2] >= 3000);
    }
    CHECK_EQ(c.state, COACH_HARD);

    /* It ends when the pressure is right again, and nothing dips without a reason. */
    on_teeth(150);
    wait(2000);
    CHECK_EQ(c.state, COACH_GOOD);
    brush_hard(150, 10000);
    CHECK_EQ(dips_seen, 0);
    static const struct { double g; int trouble; } quiet[] = { { 20, WORKS }, { 150, WORKS }, { 400, MISSING }, { 400, SILENT } };
    for (unsigned i = 0; i < sizeof quiet / sizeof quiet[0]; i++) {
        begin(&k);
        trouble = quiet[i].trouble;
        start();
        on_teeth(quiet[i].g);
        wait(2000);
        brush_hard(quiet[i].g, 10000);
        CHECK_EQ(dips_seen, 0);
    }
    /* None just before the pause, where the two would blur into one. */
    for (uint32_t from = 27500; from < 30000; from += 100) {
        begin(&k);
        start();
        on_teeth(150);
        while (s.app.t < from) one(false);
        brush_hard(400, 4000);
        CHECK(dips_seen > 0);
        for (int i = 0; i < dips_seen; i++)
            CHECK(dip_at[i] % CFG_QUADRANT_MS > CFG_PAUSE_MS + CFG_START_MS && dip_at[i] % CFG_QUADRANT_MS < CFG_QUADRANT_MS - 250);
        CHECK(dips_seen % 2 == 0 || s.app.t - dip_at[dips_seen - 1] < 400); /* or in the middle of a pair */
    }
    /* Switched off, the screen still tells. */
    begin(&k);
    settings_put(&set, SET_DIPS, 0);
    start();
    on_teeth(400);
    wait(2300);
    brush_hard(400, 10000);
    CHECK(dips_seen == 0 && c.state == COACH_HARD);
}

/* The gauge can break in the middle of a dip. */
static void a_dip_hides_no_fault(void)
{
    calibration_t k = calibrated();
    for (int cut = 0; cut < 2; cut++) {
        begin(&k);
        start();
        on_teeth(400);
        for (int i = 0; i < 6000 && !s.app.dip_pm; i++) one(false);
        CHECK(s.app.dip_pm > 0);
        if (cut) trouble = MISSING; else s.motor_ma = 3000;
        wait(cut ? 5 : 600);
        if (cut) CHECK_EQ(c.state, COACH_NONE);
        else CHECK_EQ(s.app.fault, FAULT_OVERCURRENT);
    }
    /* One tap stops it then too. */
    begin(&k);
    start();
    on_teeth(400);
    for (int i = 0; i < 6000 && !s.app.dip_pm; i++) one(false);
    press();
    CHECK(s.app.state != ST_RUN && s.out.drive.mode == DRIVE_OFF);
}

static void random_gauge(void)
{
    begin(&(calibration_t){ CALIBRATION_FORMAT, 0, 4000, 150 });
    for (int i = 0; i < 400000; i++) {
        if (rand() % 5000 == 0) s.in.button = !s.in.button;
        app_set_dip(&s.app, coach_dip(&c));
        sim_step(&s);
        gauge.ok = rand() % 3000 != 0;
        gauge.fresh = rand() % 20 == 0;
        if (gauge.fresh) gauge.counts = (int32_t)((uint32_t)rand() << 17 ^ (uint32_t)rand() << 2) >> rand() % 30;
        coach_step(&c, &s.app, &set, &gauge, rand() % 50 == 0);
        if (rand() % 3000 == 0) coach_cal_push(&c);
        CHECK(c.state <= COACH_HARD && c.step <= CAL_FAILED);
        if (s.app.state == ST_SLEEP) app_init(&s.app, WAKE_BUTTON);
    }
}

void test_coach(void)
{
    RUN(calibration_finds_the_scale);
    RUN(verdicts);
    RUN(nothing_is_claimed_without_proof);
    RUN(zero_is_corrected_at_the_start);
    RUN(calibration_refuses_bad_values);
    RUN(pressing_too_hard_dips_the_motor);
    RUN(a_dip_hides_no_fault);
    RUN(random_gauge);
}
