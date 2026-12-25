/* Brushing feedback: from a strain gauge to the light, with the whole toothbrush running. */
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
    settings_put(&set, SET_LIGHT, 0);
    one(false);
    CHECK_EQ(c.state, COACH_NONE);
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
}

static bool lit(light_t l) { return l.r || l.g || l.b; }
static void light_works_without_colour(void)
{
    int on[4] = { 0 }, changes[4] = { 0 };
    for (int st = COACH_NONE; st <= COACH_HARD; st++)
        for (uint32_t ms = 0; ms < 4000; ms++) {
            on[st] += lit(coach_light(st, ms));
            changes[st] += lit(coach_light(st, ms)) != lit(coach_light(st, ms + 1));
        }
    CHECK(on[COACH_NONE] == 0 && on[COACH_LIGHT] == 4000 && on[COACH_GOOD] == 4000);
    CHECK(changes[COACH_LIGHT] == 0 && changes[COACH_GOOD] == 0 && changes[COACH_HARD] == 20);
    CHECK(coach_light(COACH_LIGHT, 0).g * 5 < coach_light(COACH_GOOD, 0).g);
}

static void random_gauge(void)
{
    begin(&(calibration_t){ CALIBRATION_FORMAT, 0, 4000, 150 });
    for (int i = 0; i < 400000; i++) {
        if (rand() % 5000 == 0) s.in.button = !s.in.button;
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
    RUN(light_works_without_colour);
    RUN(random_gauge);
}
