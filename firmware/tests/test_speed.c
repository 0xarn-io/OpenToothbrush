/* Measuring the motor's speed from its current. The motor here is a simple model with the sellers' figures; how
 * strong a real one's ripple is, isn't known. */
#include "check.h"
#include "config.h"
#include "sim.h"
#include "speed.h"
#include <math.h>
#include <stdlib.h>

typedef struct {
    double rpm;        /* at 3 V with no load */
    double ohm, i0;    /* winding; no-load current */
    double ripple;     /* share of the motor's own voltage */
    double uneven;     /* the same, 2 and 4 times a turn: windings that aren't alike */
    double noise_uv;
    double load;       /* A, while brushing, on top of what the drive takes */
    int poles;
} motor_t;
static const motor_t usual = { 15000, 1.1, 0.18, 0.06, 0.02, 1000, 0, 3 };

#define TAU 6.283185307179586
#define GEAR (22.0 / 9.0)
static sim_t s;
static speed_t sp;
static double w, angle, amps, late;
static int saves;

static double noise(void) { return (rand() % 2001 - 1000) / 1000.0; }
static double swings(void) { return w / TAU / GEAR; }

/* One ms: four samples 250 us apart, each of the drive's average and with the board's 100 us filter. */
static void one(const motor_t *m, bool even)
{
    static double seen;
    double ke = (3.0 - m->i0 * m->ohm) / (m->rpm * TAU / 60.0), ohm = m->ohm + 0.4, sum = 0;
    uint32_t uv[SPEED_SAMPLES];
    double volts = s.out.drive.duty_pm / 1000.0 * s.app.batt_mv / 1000.0, duty = s.out.drive.duty_pm / 1000.0;
    for (int k = 0; k < 100; k++) {
        const double dt = 1e-5;
        double own = ke * w * (1 + m->ripple * cos(2 * m->poles * angle) + m->uneven * (cos(2 * angle) + cos(4 * angle + 1)));
        if (duty > 0) amps += (volts - own - amps * ohm) / 0.5e-3 * dt; /* 0.5 mH */
        else amps = 0;
        /* The crank loads the motor twice in each swing. */
        double swing = angle / GEAR, drag = ke * (m->i0 + (0.10 + m->load) * (1 - 0.8 * cos(2 * swing) + 0.3 * cos(swing)));
        w += (ke * amps - (w > 0 ? drag : 0)) / 1.1e-7 * dt;
        if (w < 0) w = 0;
        angle += w * dt;
        seen += (amps * duty * CFG_SHUNT_MOHM * 1000.0 - seen) * dt / 1e-4;
        sum += amps;
        if (k % 25 == 0) {
            double v = seen + noise() * m->noise_uv;
            uv[k / 25] = (uint32_t)(v > 0 ? v / 230 + 0.5 : 0) * 230; /* the converter's steps */
        }
    }
    s.motor_ma = duty > 0 ? (sum * 10.0 > 0 ? sum * 10.0 : 0) / duty : 0;
    app_set_trim(&s.app, sp.trim);
    sim_step(&s);
    saves += speed_step(&sp, &s.app, uv, even);
}
static void run(const motor_t *m, int ms) { while (ms--) one(m, late == 0 || rand() / (RAND_MAX + 1.0) >= late); }

static void begin(const motor_t *m, uint16_t trim)
{
    sim_init(&s, WAKE_BUTTON);
    speed_init(&sp, trim, 0);
    w = angle = amps = late = 0;
    saves = 0;
    run(m, 100);
    s.in.button = true; run(m, 150); s.in.button = false; run(m, 50);
    CHECK_EQ(s.app.state, ST_RUN);
}
/* From the menu to the end. */
static void calibrate(const motor_t *m, uint16_t trim, uint8_t level)
{
    sim_init(&s, WAKE_BUTTON);
    speed_init(&sp, trim, 0);
    app_set_level(&s.app, level);
    w = angle = amps = 0;
    saves = 0;
    run(m, 100);
    speed_push(&sp);
    CHECK_EQ(sp.step, SPEED_AIR);
    s.in.button = true; run(m, 150); s.in.button = false;
    for (int i = 0; i < 30000 && (sp.step == SPEED_AIR || sp.step == SPEED_BUSY); i++) run(m, 1);
}
static double steady_swings(const motor_t *m)
{
    double sum = 0;
    run(m, 500);
    for (int i = 0; i < 500; i++) { run(m, 1); sum += swings(); }
    return sum / 500;
}

static void finds_the_speed(void)
{
    late = 0;
    static const double aim[LEVELS] = { 50, 60, 70 };
    for (int rpm = 12500; rpm <= 18000; rpm += 500)
        for (uint8_t level = 0; level < LEVELS; level++) {
            motor_t m = usual;
            m.rpm = rpm;
            m.ohm = 0.8 + rand() % 7 / 10.0;
            calibrate(&m, 1000, level);
            CHECK_EQ(sp.step, SPEED_DONE);
            CHECK_EQ(saves, 1);
            double hz = steady_swings(&m);
            CHECK(fabs(hz / aim[level] - 1) < 0.03);
            CHECK(fabs(sp.hz * 100.0 / s.app.cart->ripple_x100 / hz - 1) < 0.02);
            CHECK(s.app.t < 15000);
        }
}

/* The reason for all this: brushing, with the trim and without. */
static void motors_brush_alike(void)
{
    static const int rpm[] = { 13000, 15000, 17000 };
    double plain[3], trimmed[3];
    for (int i = 0; i < 3; i++) {
        motor_t m = usual;
        m.rpm = rpm[i];
        calibrate(&m, 1000, 2);
        uint16_t trim = sp.trim;
        m.load = 0.16 * rpm[i] / 15000.0; /* the same force */
        begin(&m, 1000); plain[i] = steady_swings(&m);
        begin(&m, trim); trimmed[i] = steady_swings(&m);
    }
    printf("     swings while brushing: %.0f %.0f %.0f, trimmed %.0f %.0f %.0f\n", plain[0], plain[1], plain[2], trimmed[0], trimmed[1], trimmed[2]);
    CHECK(plain[2] - plain[0] > 12);
    for (int i = 0; i < 3; i++) CHECK(trimmed[i] > 62 && trimmed[i] < 70);
}

static void doubt_changes_nothing(void)
{
    motor_t bad[] = { usual, usual, usual, usual, usual };
    bad[0].ripple = bad[0].uneven = 0;      /* nothing to see */
    bad[1].rpm = 24000;                     /* another kind of motor */
    bad[2].rpm = 8000;
    bad[3].load = 0.4;                      /* not in the air */
    bad[4].poles = 5; bad[4].uneven = 0;    /* another count of ripples */
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        calibrate(&bad[i], 900, 2);
        CHECK_EQ(sp.step, SPEED_FAILED);
        CHECK(sp.trim == 900 && saves == 0);
    }
    /* Badly matched windings must not make a fast motor look slow. */
    int done = 0;
    for (int rpm = 12500; rpm <= 18000; rpm += 500) {
        motor_t m = usual;
        m.rpm = rpm; m.ripple = 0.03; m.uneven = 0.06;
        calibrate(&m, 1000, 2);
        if (sp.step != SPEED_DONE) continue;
        done++;
        CHECK(fabs(steady_swings(&m) / 70 - 1) < 0.03);
    }
    CHECK(done >= 10);
    /* Stopped in the middle, given up, or samples that never come evenly. */
    calibrate(&usual, 900, 2);
    CHECK_EQ(sp.step, SPEED_DONE);
    sim_init(&s, WAKE_BUTTON);
    speed_init(&sp, 900, 0);
    speed_push(&sp);
    CHECK(!speed_busy(&sp));
    w = 0;
    run(&usual, 100);
    s.in.button = true; run(&usual, 150); s.in.button = false; run(&usual, 1500);
    CHECK(speed_busy(&sp) && sp.trim == 1000);
    s.in.button = true; run(&usual, 150);
    CHECK(sp.step == SPEED_FAILED && sp.trim == 900);
    begin(&usual, 900);
    speed_push(&sp);
    run(&usual, 1000);
    CHECK(speed_busy(&sp));
    speed_cancel(&sp);
    CHECK(sp.step == SPEED_OFF && sp.trim == 900);
    late = 0.5;
    calibrate(&usual, 900, 2);
    CHECK(sp.step == SPEED_FAILED && sp.trim == 900);
    late = 0.002; /* now and then doesn't matter */
    calibrate(&usual, 900, 2);
    CHECK_EQ(sp.step, SPEED_DONE);
    late = 0;
    /* The other drive has no such ripple. */
    sim_init(&s, WAKE_BUTTON);
    s.in.id_code = ID_SONIC;
    speed_init(&sp, 1000, 0);
    speed_push(&sp);
    CHECK(sim_start(&s));
    speed_step(&sp, &s.app, (uint32_t[SPEED_SAMPLES]){ 0 }, true);
    CHECK_EQ(sp.step, SPEED_FAILED);
    /* Nonsense in storage */
    static const uint32_t odd[] = { 0, 100, CFG_TRIM_MIN - 1, CFG_TRIM_MAX + 1, 65536 + 1000, UINT32_MAX };
    for (unsigned i = 0; i < sizeof odd / sizeof odd[0]; i++) { speed_init(&sp, odd[i], 0); CHECK_EQ(sp.trim, 1000); }
    app_init(&s.app, WAKE_BUTTON);
    CHECK(!app_set_trim(&s.app, 0) && !app_set_trim(&s.app, 2000) && s.app.trim_pm == 1000);
}

/* The pinion slips on the motor's shaft in a hard jam. Then only the motor itself turns. */
static void slipping_gear_is_noticed(void)
{
    calibrate(&usual, 1000, 2);
    CHECK_EQ(sp.step, SPEED_DONE);
    uint16_t trim = sp.trim, air = sp.air_ma;
    CHECK(air > 200 && air < 350);
    motor_t brushing = usual, light = usual, slips = usual;
    brushing.load = 0.16;
    light.load = -0.02;                     /* the drive has run in a little */
    slips.load = -0.0999;
    for (uint8_t level = 0; level < LEVELS; level++) {
        begin(&brushing, trim);
        sp.air_ma = air;
        app_set_level(&s.app, level);
        for (int i = 0; i < 6000; i++) { run(i < 3000 ? &brushing : &light, 1); CHECK(!speed_slips(&sp)); }
        run(&slips, 2500);
        CHECK(speed_slips(&sp) && s.app.state == ST_RUN);
        run(&brushing, 100);
        CHECK(!speed_slips(&sp));
    }
    begin(&slips, trim);                    /* nothing to compare with */
    run(&slips, 4000);
    CHECK(!speed_slips(&sp));
    speed_init(&sp, 1000, 5000); CHECK_EQ(sp.air_ma, 0);
    speed_init(&sp, 1000, 10); CHECK_EQ(sp.air_ma, 0);
}

/* How weak the ripple may be before it can't be found. */
static void weak_ripple(void)
{
    motor_t m = usual;
    m.uneven = 0.01;
    int wrong = 0;
    for (m.ripple = 0.08; m.ripple > 0.0005; m.ripple /= 2) {
        int found = 0;
        for (int i = 0; i < 6; i++) {
            m.rpm = 13000 + 800 * i;
            m.noise_uv = 2000;
            calibrate(&m, 1000, 2);
            found += sp.step == SPEED_DONE;
            if (sp.step == SPEED_DONE) wrong += fabs(steady_swings(&m) / 70 - 1) > 0.04;
        }
        printf("     ripple %.2f %%: found %d of 6\n", m.ripple * 100, found);
        if (m.ripple > 0.03) CHECK_EQ(found, 6);
    }
    CHECK_EQ(wrong, 0);
}

void test_speed(void)
{
    RUN(finds_the_speed);
    RUN(motors_brush_alike);
    RUN(doubt_changes_nothing);
    RUN(slipping_gear_is_noticed);
    RUN(weak_ripple);
}
