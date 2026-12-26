/* Touch pads: a round fingertip on the drawn pads, together with core/. */
#include "check.h"
#include "config.h"
#include "sim.h"
#include "touch.h"
#include "ui.h"
#include <stdlib.h>
#include <string.h>

/* The same on every computer. */
static uint32_t seed = 1;
static int dice(void) { seed = seed * 1103515245u + 12345u; return (int)(seed >> 16 & 0x7FFF); }

static touch_t t;
static sim_t brush;
static uint32_t now, starts, stops, restarts;
static int swipes[5];
static uint32_t on_ms, off_ms, most_on_ms;
static double finger_x, finger_y, finger_r; /* mm; radius 0: nothing there */
static double film;                         /* water: counts on every pad */
static int noise;
static double leak = 0.1; /* of a pad's signal, to each pad whose line passes behind it. A guess */
static bool dead, frozen;
static uint32_t busy_ms;
static uint8_t seen[PADS];                  /* the chip wants readings that agree */
static uint8_t chip_touched;

/* Left, bottom, width, height in mm, from hardware's layout: 15 x 17.5 in all, 0.5 between pads. */
static const double pad[PADS][4] = {
    [PAD_UP] = { -7.5, 4, 15, 4.75 }, [PAD_DOWN] = { -7.5, -8.75, 15, 4.75 },
    [PAD_LEFT] = { -7.5, -3.5, 4.5, 7 }, [PAD_RIGHT] = { 3, -3.5, 4.5, 7 }, [PAD_MID] = { -2.5, -3.5, 5, 7 },
};

static double covered(int p) /* mm2 under the finger */
{
    double a = 0;
    if (finger_r <= 0) return 0;
    for (double x = pad[p][0] + 0.25; x < pad[p][0] + pad[p][2]; x += 0.5)
        for (double y = pad[p][1] + 0.25; y < pad[p][1] + pad[p][3]; y += 0.5)
            if ((x - finger_x) * (x - finger_x) + (y - finger_y) * (y - finger_y) < finger_r * finger_r) a += 0.25;
    return a;
}

static touch_sample_t measure(void)
{
    static touch_sample_t s;
    if (frozen) return s;
    s = (touch_sample_t){ .busy = busy_ms > 0 };
    double own[PADS];
    for (int p = 0; p < PADS; p++) own[p] = covered(p) * 1.4 / (p == PAD_MID ? 1.0 : 1.6);
    for (int p = 0; p < PADS; p++) {
        double d = own[p] + film;
        if (p != PAD_DOWN) d += leak * own[PAD_DOWN];
        if (p == PAD_UP) d += leak * own[PAD_LEFT];
        if (p == PAD_RIGHT) d += leak * own[PAD_MID];
        s.reference[p] = 600;
        s.signal[p] = (uint16_t)(600 + d + dice() % (2 * noise + 1) - noise);
        bool over = s.signal[p] >= 600 + TOUCH_THRESHOLD(p) * (chip_touched & 1u << p ? 3 : 4) / 4;
        seen[p] = over == !!(chip_touched & 1u << p) ? 0 : (uint8_t)(seen[p] + 1);
        if (seen[p] >= 2) { chip_touched ^= (uint8_t)(1u << p); seen[p] = 0; }
    }
    s.touched = chip_touched;
    return s;
}

static void run(uint32_t ms)
{
    while (ms--) {
        touch_sample_t s;
        bool is_new = !dead && now % 20u == 0;
        if (is_new) s = measure();
        if (busy_ms) busy_ms--;
        touch_update(&t, is_new ? &s : NULL, brush.app.state == ST_RUN);
        swipes[t.dir] += t.dir != DIR_NONE;
        restarts += t.restart;
        static uint32_t press_ms;
        if (t.start) { starts++; press_ms = 45; }
        /* Asleep, a start begins core/ again, as the chip layer does. */
        if (press_ms && brush.out.sleep) { app_init(&brush.app, WAKE_BUTTON); press_ms = 45; }
        brush.in.button = press_ms > 0;
        if (press_ms) press_ms--;
        brush.in.hold_off = t.stop;
        bool ran = brush.app.state == ST_RUN;
        sim_step(&brush);
        stops += ran && brush.app.state != ST_RUN;
        if (t.stop) CHECK(brush.out.drive.mode == DRIVE_OFF);
        if (brush.out.drive.mode != DRIVE_OFF) { on_ms++; off_ms = 0; }
        else if (++off_ms >= GUARD_OFF_RESET_MS) on_ms = 0;
        if (on_ms > most_on_ms) most_on_ms = on_ms;
        now++;
    }
}

static void clear(void)
{
    starts = stops = restarts = 0;
    memset(swipes, 0, sizeof swipes);
}
static void begin(void)
{
    touch_init(&t, true);
    sim_init(&brush, WAKE_BUTTON);
    brush.ignore_sleep = true;
    finger_r = film = 0;
    noise = 2;
    dead = frozen = false;
    busy_ms = 0;
    chip_touched = 0;
    memset(seen, 0, sizeof seen);
    on_ms = off_ms = most_on_ms = 0;
    run(500);
    clear();
}

/* It lands and lifts over 30 ms, and rolls a little. */
static void touch_for(double x, double y, double r, uint32_t ms, double dx, double dy)
{
    for (uint32_t i = 0; i < ms; i++) {
        double part = i < 15 ? i / 15.0 : ms - i < 15 ? (ms - i) / 15.0 : 1;
        finger_x = x + dx * i / ms;
        finger_y = y + dy * i / ms;
        finger_r = r * (0.3 + 0.7 * part);
        run(1);
    }
    finger_r = 0;
}
static double jitter(double most) { return most * (dice() % 201 - 100) / 100.0; }
static void tap(void) { touch_for(jitter(2), jitter(2), 5 + jitter(1.5), 80 + (uint32_t)dice() % 150, jitter(0.5), jitter(0.5)); }
static void double_tap(void) { tap(); run(100 + (uint32_t)dice() % 150); tap(); run(200); }
static bool running(void) { return brush.app.state == ST_RUN; }

static void two_taps_start_one_stops(void)
{
    begin();
    for (int i = 1; i <= 200; i++) {
        tap(); run(1000);
        CHECK(!running());
        double_tap();
        CHECK(running());
        CHECK_EQ(starts, i);
        run(1000);
        tap(); run(120);
        CHECK(!running());
        CHECK_EQ(stops, i);
        run(2500);
    }
    CHECK_EQ(swipes[1] + swipes[2] + swipes[3] + swipes[4], 0);
    /* Somebody who also stops with two taps doesn't start it again. */
    for (int i = 0; i < 100; i++) {
        double_tap(); run(1000);
        CHECK(running());
        double_tap(); run(2500);
        CHECK(!running());
    }
}

static void swipes_are_told_apart(void)
{
    static const double way[5][2] = { { 0 }, { 0, 1 }, { 0, -1 }, { -1, 0 }, { 1, 0 } };
    int missed = 0;
    for (int on = 0; on < 2; on++) {
        int gone[5] = { 0 };
        begin();
        if (on) { double_tap(); run(1000); }
        for (int n = 1; n <= 60; n++)
            for (int d = DIR_UP; d <= DIR_RIGHT; d++) {
                double l = d <= DIR_DOWN ? 13 : 11, x = way[d][0], y = way[d][1];
                touch_for(-x * l / 2 + jitter(1), -y * l / 2 + jitter(1), 5.5 + jitter(1.5), 130 + (uint32_t)dice() % 300,
                          x * l + jitter(1.5), y * l + jitter(1.5));
                run(400);
                missed += swipes[d] != n - gone[d];
                gone[d] = n - swipes[d];
                if (on && !running()) { run(2500); double_tap(); run(1000); } /* time was up */
            }
        for (int d = DIR_UP; d <= DIR_RIGHT; d++) CHECK(gone[d] >= 0); /* never taken for another */
        if (!on) CHECK_EQ(starts, 0);
    }
    CHECK(missed <= 2); /* of 480. A wide thumb covers both sides, so a short swipe can be missed */
}

static void a_held_thumb_never_starts(void)
{
    begin();
    for (int i = 0; i < 300; i++) { /* gripping, shifting the hand */
        touch_for(jitter(5), jitter(7), 6 + jitter(2), 1000 + (uint32_t)dice() % 3000, jitter(4), jitter(4));
        run((uint32_t)dice() % 1000);
    }
    CHECK_EQ(starts, 0);
    /* Already there at power-on. */
    finger_r = 6;
    run(100);
    touch_init(&t, true);
    run(200);
    finger_r = 0; run(150); tap(); run(500);
    CHECK_EQ(starts, 0);
    /* But a touch that woke the brush counts. */
    run(1000);
    finger_x = finger_y = 0; finger_r = 5;
    touch_init(&t, false);
    run(100);
    finger_r = 0; run(150); tap(); run(200);
    CHECK_EQ(starts, 1);
}

static void a_covered_pad_stops_the_motor(void)
{
    begin();
    double_tap(); run(1000);
    finger_x = finger_y = 0; finger_r = 7; /* a resting thumb looks the same as water */
    run(2500);
    CHECK(running() && t.state == TOUCH_OK);
    run(1000);
    CHECK(running() && t.state == TOUCH_LIFT);
    run(5000);
    CHECK(!running() && t.state == TOUCH_LIFT);
    run(600000);                      /* held for good: never again, and it may sleep */
    CHECK(!running() && !t.active);
    finger_r = 0; run(1000);
    CHECK(t.state == TOUCH_OK);
    CHECK_EQ(starts, 1);
    double_tap();
    CHECK(running());
    /* Lifted in time: nothing happens, however often. */
    clear();
    for (int i = 0; i < 12; i++) { touch_for(0, 0, 7, 6000, 1, 1); run(500); }
    CHECK_EQ(stops, 0);
    /* A film of water. */
    begin();
    double_tap(); run(1000);
    film = 30;
    run(8200);
    CHECK(!running());
    run(60000);
    double_tap(); run(500);
    CHECK_EQ(starts, 1);
}

static void a_failed_chip_stops_the_motor(void)
{
    begin();
    double_tap(); run(1000);
    dead = true; run(75);
    CHECK(running());                 /* one lost reading is no reason */
    dead = false; run(100);
    CHECK(running());
    dead = true; run(125);
    CHECK(!running());
    run(1000);
    CHECK(t.state == TOUCH_LOST);
    dead = false; finger_r = 5; run(100); /* comes back while touched */
    finger_r = 0; run(150); tap(); run(3000);
    CHECK_EQ(starts, 1);
    CHECK(t.state == TOUCH_OK);
    double_tap();
    CHECK(running());
    run(1000);
    /* It restarts: 250 ms of silence, then it adjusts itself. */
    dead = true; run(250); dead = false; busy_ms = 100; run(200);
    CHECK(!running());
    run(2500); double_tap();
    CHECK(running());
    run(1000);
    busy_ms = 300; run(400);          /* a short adjustment is normal */
    CHECK(running());
    busy_ms = 2000; run(600);
    CHECK(!running());
    run(3000); double_tap();
    CHECK(running());
    /* It answers, but always the same. */
    frozen = true; run(9900);
    CHECK(running());
    run(200);
    CHECK(!running());
    CHECK_EQ(restarts, 1);
    run(10000);
    CHECK_EQ(restarts, 2);
    /* Never there at all. */
    begin();
    dead = true;
    touch_init(&t, true);
    for (int i = 0; i < 20; i++) { double_tap(); run(300); }
    CHECK_EQ(starts, 0);
}

static void flicker_does_not_start(void)
{
    /* Drops and foam: short contacts at random, close together. */
    begin();
    for (int i = 0; i < 3000; i++) {
        touch_for(jitter(7), jitter(9), 1.5 + jitter(1), 20 + (uint32_t)dice() % 100, 0, 0);
        run((uint32_t)dice() % 60);
    }
    CHECK_EQ(starts, 0);
}

static void motor_limit_holds(void)
{
    begin();
    for (int i = 0; i < 12000; i++) {
        switch (dice() % 6) {
        case 0: double_tap(); break;
        case 1: tap(); break;
        case 2: touch_for(jitter(5), jitter(7), 5, 200, jitter(12), jitter(12)); break;
        case 3: touch_for(0, 0, 7, (uint32_t)dice() % 2000, 0, 0); break;
        case 4: dead = dice() % 20 == 0; run(50); dead = false; break;
        default: run((uint32_t)dice() % (i % 40 ? 400 : 160000)); break;
        }
    }
    CHECK(starts > 50);
    CHECK(most_on_ms <= GUARD_MAX_ON_MS);
    CHECK(!brush.guard.tripped);
}

/* The travel lock is in ui.c; this is how the chip layer joins the parts. */
static ui_t ui;
static settings_t set;
static uint32_t lit;
static void show(direction_t dir, uint32_t ms)
{
    while (ms--) {
        brush.in.hold_off = ui.locked;
        sim_step(&brush);
        ui_step(&ui, &brush.app, &set, &(ui_in_t){ .dir = dir });
        lit += ui.view.on;
        dir = DIR_NONE;
    }
}
static bool says(const char *title, const char *text) { return ui.view.on && !strcmp(ui.view.title, title) && !strcmp(ui.view.main, text); }

static void travel_lock(void)
{
    settings_init(&set);
    begin();
    ui_init(&ui, false);
    show(DIR_NONE, 300);
    show(DIR_UP, 100);
    for (int i = 0; i < 5; i++) show(DIR_RIGHT, 100);
    CHECK(says("Travel lock", "Swipe up"));
    show(DIR_DOWN, 100);
    CHECK(!ui.locked);
    show(DIR_UP, 100);
    CHECK(ui.locked && says("Travel lock", "On"));
    show(DIR_NONE, 3000);
    CHECK(!ui.view.on);

    /* Locked, also after a restart: no press starts it, and the screen stays dark. */
    ui_init(&ui, true);
    app_init(&brush.app, WAKE_BUTTON);
    brush.motor_ms = 0;
    lit = 0;
    for (int i = 0; i < 200; i++) {
        brush.in.button = i & 1;
        show(i % 3 ? DIR_LEFT : i % 2 ? DIR_UP : DIR_DOWN, 100);
    }
    brush.in.button = true;
    show(DIR_NONE, 60000);
    CHECK_EQ(brush.motor_ms, 0);
    CHECK_EQ(lit, 0);
    CHECK(ui.locked);
    brush.in.button = false;
    show(DIR_RIGHT, 100);
    CHECK(says("Locked", "Swipe left"));
    show(DIR_NONE, 3100);              /* too slow */
    CHECK(!ui.view.on);
    show(DIR_LEFT, 100);
    CHECK(ui.locked);
    show(DIR_RIGHT, 1000); show(DIR_UP, 100); show(DIR_LEFT, 100); /* something in between */
    CHECK(ui.locked);
    show(DIR_RIGHT, 1000); show(DIR_LEFT, 100);
    CHECK(!ui.locked && says("Hello", "Double tap"));
    show(DIR_NONE, 5000);
    CHECK_EQ(brush.motor_ms, 0);       /* unlocking is not starting */

    /* A charging pad ends it. */
    ui_init(&ui, true);
    app_init(&brush.app, WAKE_DOCK);
    brush.in.dock = brush.in.chg_active = true;
    show(DIR_NONE, 1000);
    CHECK(!ui.locked);
    CHECK_EQ(brush.motor_ms, 0);
}

void test_touch(void)
{
    RUN(two_taps_start_one_stops);
    RUN(swipes_are_told_apart);
    RUN(a_held_thumb_never_starts);
    RUN(a_covered_pad_stops_the_motor);
    RUN(a_failed_chip_stops_the_motor);
    RUN(flicker_does_not_start);
    RUN(motor_limit_holds);
    RUN(travel_lock);
}
