/* Display and menu, run together with the whole toothbrush. */
#include "check.h"
#include "config.h"
#include "link.h"
#include "sim.h"
#include "ui.h"
#include <stdlib.h>
#include <string.h>

static sim_t s;
static ui_t ui;
static settings_t set;
static bool full;
static pair_t pair;
static bool gauge;
static coach_state_t verdict;
static cal_step_t cal;
static speed_step_t speed;
static bool slips;
static touch_state_t touch;
static link_t lnk;
static record_t rec;
static int saves;
static const char *folder;

static void begin(wake_t wake)
{
    settings_init(&set);
    sim_init(&s, wake);
    ui_init(&ui, false);
    settings_apply(&set, &s.app);
    full = false;
    pair = PAIR_NONE;
    gauge = false;
    verdict = COACH_NONE;
    cal = CAL_OFF;
    speed = SPEED_OFF;
    touch = TOUCH_OK;
    memset(&lnk, 0, sizeof lnk);
    memset(&rec, 0, sizeof rec);
    saves = 0;
}

static bool fits(const char *text)
{
    size_t word = 0;
    if (strlen(text) > 16) return false;
    for (; *text; text++) {
        word = *text == ' ' ? 0 : word + 1;
        if (word > LINE_CHARS && !strchr("0123456789", *text)) return false;
    }
    return true;
}

static bool one(direction_t d)
{
    s.in.hold_off = ui.locked; /* as control.c does */
    sim_step(&s);
    bool changed = ui_step(&ui, &s.app, &set, &(ui_in_t){ .dir = d, .moved = d != DIR_NONE, .full = full, .pair = pair, .code = 1234,
                                                             .gauge = gauge, .coach = verdict, .cal = cal, .speed = speed, .slips = slips, .touch = touch });
    saves += link_step(&lnk, &s.app, &rec);
    if (ui.ask_pair) link_pair(&lnk);
    if (s.out.drive.mode != DRIVE_OFF) CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_OFF);
    CHECK(fits(ui.view.title) && fits(ui.view.main));
    if (s.app.state == ST_RUN || s.app.state == ST_FAULT) CHECK(ui.view.on);
    return changed;
}
static void wait(uint32_t ms) { while (ms--) one(DIR_NONE); }
/* After core/ has gone to sleep with the display still on, control.c starts it again. */
static void press(void)
{
    if (s.app.state == ST_SLEEP) { app_init(&s.app, WAKE_BUTTON); settings_apply(&set, &s.app); }
    s.in.button = true; wait(150); s.in.button = false; wait(50);
}
static void until_running(void)
{
    for (int i = 0; i < 3000 && s.app.state != ST_RUN; i++) one(DIR_NONE);
    CHECK_EQ(s.app.state, ST_RUN);
}
static bool shows(const char *title, const char *text)
{
    bool ok = !strcmp(ui.view.title, title) && !strcmp(ui.view.main, text);
    if (!ok) printf("shows \"%s\" / \"%s\"\n", ui.view.title, ui.view.main);
    return ok;
}

static void picture(const char *name)
{
    static screen_t scr;
    ui_draw(&ui.view, &scr);
    if (ui.view.inverted) for (size_t i = 0; i < sizeof scr.dots; i++) scr.dots[i] ^= 0xFF;
    if (!folder) return;
    char path[300];
    snprintf(path, sizeof path, "%s/%s.pbm", folder, name);
#ifdef _MSC_VER
    FILE *f = 0;
    fopen_s(&f, path, "w");
#else
    FILE *f = fopen(path, "w");
#endif
    CHECK(f != 0);
    if (!f) return;
    fprintf(f, "P1\n%d %d\n", SCREEN_W, SCREEN_H);
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < SCREEN_W; x++) fputs(screen_dot(&scr, x, y) ? "1 " : "0 ", f);
        fputc('\n', f);
    }
    fclose(f);
}

static void letters(void)
{
    static screen_t scr;
    screen_clear(&scr);
    screen_text(&scr, 0, 0, false, "L", 1);
    int lit = 0;
    for (int y = 0; y < 16; y++) for (int x = 0; x < 10; x++) lit += screen_dot(&scr, x, y);
    CHECK(lit == 9 * 4);
    CHECK(!screen_dot(&scr, 6, 2) && screen_dot(&scr, 0, 2)); /* not mirrored, not upside down */
    CHECK(screen_dot(&scr, 6, 12));
    /* Drawing outside must not touch other memory. */
    struct { uint8_t a[64]; screen_t s; uint8_t b[64]; } m;
    memset(&m, 0, sizeof m);
    screen_text(&m.s, -20, -5, true, "ABCDEFGHIJKLMNOP\x7f\x80\n", 19);
    screen_text(&m.s, 55, 120, true, "XYZ", 3);
    screen_digit(&m.s, 55, 120, 8);
    screen_tick(&m.s, 55, 120);
    CHECK_EQ(screen_words(&m.s, 100, true, "One two three four"), 4);
    screen_fill(&m.s, -100, -100, 1000, 1000);
    for (int i = 0; i < 64; i++) CHECK(m.a[i] == 0 && m.b[i] == 0);
}

/* What the display gets, read back the way its datasheet says that it shows it. */
static void pieces_for_the_display(void)
{
    static screen_t scr;
    static uint8_t p[PIECES][PIECE];
    for (size_t i = 0; i < sizeof scr.dots; i++) scr.dots[i] = (uint8_t)rand();
    for (int turned = 0; turned < 2; turned++) {
        int wrong = 0;
        for (int i = 0; i < PIECES; i++) screen_piece(p[i], &scr, i, SCREEN_TALL, turned);
        for (int y = 0; y < 128; y++) for (int x = 0; x < 64; x++) {
            bool dot = p[y / 8][x] >> y % 8 & 1;
            wrong += dot != screen_dot(&scr, turned ? 63 - x : x, turned ? 127 - y : y);
        }
        CHECK_EQ(wrong, 0);
        for (int i = 0; i < PIECES; i++) screen_piece(p[i], &scr, i, SCREEN_LYING, turned);
        for (int row = 0; row < 64; row++) for (int col = 0; col < 128; col++) {
            bool dot = p[row / 8 * 2 + col / 64][col % 64] >> row % 8 & 1;
            wrong += dot != screen_dot(&scr, turned ? row : 63 - row, turned ? 127 - col : col);
        }
        CHECK_EQ(wrong, 0);
    }
}

static void a_normal_session(void)
{
    begin(WAKE_BUTTON);
    press();
    CHECK(sim_until(&s, ST_RUN, 1000));
    wait(1000);
    CHECK(!strcmp(ui.view.title, "Time left"));
    wait(28000 - s.app.t);
    CHECK(shows("Time left", "1:32"));
    CHECK_EQ(ui.view.bars, ui_bars(3300));
    picture("brushing");
    CHECK(one(DIR_DOWN));
    CHECK(shows("Speed", "Medium"));
    CHECK_EQ(s.app.level, 1);
    picture("speed");
    CHECK(one(DIR_DOWN) && !one(DIR_DOWN) && !one(DIR_LEFT));
    CHECK(shows("Speed", "Gentle"));
    wait(2000);
    CHECK(!strcmp(ui.view.title, "Time left"));
    while (s.app.state == ST_RUN) one(DIR_NONE);
    wait(1500);
    CHECK(shows("All done", "2:00"));
    picture("done");
    wait(8000);
    CHECK(ui.view.on);
    wait(1000);
    CHECK(!ui.view.on);
    CHECK_EQ(s.app.state, ST_SLEEP);
}

static void stopped_early(void)
{
    begin(WAKE_BUTTON);
    press();
    until_running();
    while (s.app.t < 65000) one(DIR_NONE);
    press();
    CHECK(shows("Ended", "1:05"));
}

static void the_menu(void)
{
    begin(WAKE_BUTTON);
    wait(500);
    CHECK(shows("Hello", "Double tap"));
    picture("ready");
    CHECK(!one(DIR_UP));             /* only opens it */
    CHECK(shows("Speed", "Normal"));
    CHECK(!one(DIR_RIGHT));
    CHECK(shows("Brush time", "2 min"));
    picture("menu");
    CHECK(one(DIR_UP));
    CHECK(shows("Brush time", "2.5 min"));
    CHECK(!one(DIR_UP));
    CHECK(!one(DIR_RIGHT));
    CHECK(shows("Screen stays on", "10 s"));
    CHECK(one(DIR_DOWN));
    one(DIR_RIGHT);
    CHECK(shows("Blue tooth", "After use"));
    picture("bluetooth");
    CHECK(!one(DIR_UP));             /* "Always" isn't offered yet */
    one(DIR_RIGHT);
    CHECK(shows("Pair phone", "Swipe up"));
    one(DIR_RIGHT);
    CHECK(shows("Travel lock", "Swipe up"));
    one(DIR_RIGHT);
    CHECK(shows("Deep sleep", "Nearly empty"));
    one(DIR_RIGHT);
    CHECK(shows("Set motor", "Swipe up"));
    one(DIR_RIGHT);                  /* round to the start; the rest needs a strain gauge */
    CHECK(shows("Speed", "Normal"));
    for (int i = 0; i < 6; i++) one(DIR_LEFT);
    CHECK(shows("Screen stays on", "5 s"));
    wait(4900);
    CHECK(ui.view.on);
    wait(200);
    CHECK(!ui.view.on);

    /* A press starts brushing from inside the menu, with the new length. */
    begin(WAKE_BUTTON);
    one(DIR_UP); one(DIR_RIGHT); one(DIR_DOWN);
    CHECK(ui.view.menu);
    press();
    until_running();
    wait(10);
    CHECK(!ui.view.menu);
    CHECK_EQ(s.app.session_ms, 60000);
}

static void problems_and_charging(void)
{
    begin(WAKE_BUTTON);
    s.in.id_code = 4095;
    press();
    CHECK(shows("Error 2", "Check drive"));
    picture("problem");
    s.in.id_code = ID_ORALB;
    wait(15000);
    CHECK(!ui.view.on);

    begin(WAKE_DOCK);
    s.in.dock = s.in.chg_active = true;
    wait(1000);
    CHECK(shows("Charge pad", "Not full yet"));
    picture("charging");
    wait(12000);
    CHECK(!ui.view.on);              /* dark on the bathroom shelf */
    one(DIR_NONE);
    CHECK_EQ(s.app.state, ST_CHARGE);
    ui_step(&ui, &s.app, &set, &(ui_in_t){ .moved = true, .full = true });
    CHECK(shows("Charge pad", "Full"));
    picture("full");
}

static void every_text_fits(void)
{
    static screen_t scr;
    for (int f = FAULT_NONE; f <= FAULT_INTERNAL; f++) {
        begin(WAKE_BUTTON);
        s.app.state = ST_FAULT;
        s.app.fault = (fault_t)f;
        ui_step(&ui, &s.app, &set, &(ui_in_t){ 0 });
        CHECK(f == FAULT_NONE || strlen(ui.view.main) > 4);
        CHECK(fits(ui.view.main));
        ui_draw(&ui.view, &scr);
    }
    for (unsigned i = 0; i < SET_COUNT; i++)
        {
        CHECK(fits(setting_defs[i].name));
        for (unsigned o = 0; o < SET_OPTIONS; o++) CHECK(fits(setting_defs[i].option[o]));
    }
    CHECK_EQ(ui_bars(0), 0);
    CHECK_EQ(ui_bars(3340), BARS);
}

static void after_brushing_the_phone_can_read(void)
{
    begin(WAKE_BUTTON);
    wait(500);
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_OFF);
    press();
    until_running();
    while (s.app.state == ST_RUN) one(DIR_NONE);
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_ON);
    CHECK(saves == 1 && rec.count == 1 && rec.finished && rec.seconds == 120 && rec.level == 2 && rec.problem == 0);
    uint8_t b[REPORT_BYTES];
    rec.count = 0x01020304;
    link_report(b, &rec, 3, 2, 70000);
    const uint8_t want[REPORT_BYTES] = { 1, 75, 0, 2, 120, 0, 1, 4, 3, 2, 1, 0x70, 0x11, 1, 0 };
    CHECK(memcmp(b, want, sizeof b) == 0);
    wait(LINK_AFTER_MS - 100);
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_ON);
    wait(200);
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_OFF);

    /* Switched off in the settings, it never comes on. */
    begin(WAKE_BUTTON);
    settings_put(&set, SET_BLUETOOTH, BT_OFF);
    press();
    until_running();
    while (s.app.t < 20000) one(DIR_NONE);
    press();
    CHECK(rec.count == 1 && !rec.finished && rec.seconds == 20);
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_OFF);
    link_pair(&lnk);
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_OFF);
}

static void problems_are_remembered(void)
{
    begin(WAKE_BUTTON);
    s.in.id_code = 4095;
    press();
    CHECK(rec.problem == FAULT_CARTRIDGE && rec.count == 0 && saves == 1);
    wait(15000);
    CHECK_EQ(saves, 1);
}

static void pairing(void)
{
    begin(WAKE_BUTTON);
    wait(100);
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_OFF);
    for (int i = 0; i < 5; i++) one(DIR_RIGHT);
    CHECK(shows("Pair phone", "Swipe up"));
    one(DIR_DOWN);
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_OFF);
    one(DIR_UP);
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_PAIR);
    pair = PAIR_WAITING;
    wait(20000);
    CHECK(shows("Pair phone", "Wait"));   /* the screen stays on */
    pair = PAIR_CODE;
    one(DIR_NONE);
    CHECK(shows("Phone code", "001234"));
    picture("pairing");
    press();                                 /* brushing always wins */
    until_running();
    CHECK_EQ(link_radio(&lnk, &s.app, &set), RADIO_OFF);
    CHECK(!ui.view.menu);
}

static void coaching(void)
{
    begin(WAKE_BUTTON);
    gauge = true;
    wait(100);
    one(DIR_UP); one(DIR_LEFT);
    CHECK(shows("Set gauge", "Swipe up"));
    one(DIR_UP);
    CHECK(ui.ask_cal && !ui.end_cal);
    static const char *const text[][2] = {
        [CAL_ZERO] = { "Don't touch", "Swipe up" }, [CAL_ZERO_BUSY] = { "Hold still", "Wait" },
        [CAL_LOAD] = { "Press 200 g", "Swipe up" }, [CAL_LOAD_BUSY] = { "Hold still", "Wait" },
        [CAL_AIR] = { "Hold in air", "Double tap" }, [CAL_DONE] = { "Set gauge", "Done" },
        [CAL_FAILED] = { "Set gauge", "Failed" },
    };
    for (cal = CAL_ZERO; cal <= CAL_FAILED; cal++) {
        one(DIR_NONE);
        CHECK(shows(text[cal][0], text[cal][1]) && !ui.end_cal);
        if (cal == CAL_LOAD) picture("calibrate");
    }
    cal = CAL_LOAD;
    wait(30000);                     /* time to find the scale */
    CHECK(shows("Press 200 g", "Swipe up"));
    one(DIR_RIGHT);                  /* leaving the page gives up */
    CHECK(ui.end_cal);
    one(DIR_LEFT);

    /* The press that the last step asks for must not end it. */
    cal = CAL_AIR;
    if (s.app.state == ST_SLEEP) app_init(&s.app, WAKE_BUTTON);
    s.in.button = true;
    for (int i = 0; i < 3000 && s.app.state != ST_RUN; i++) { one(DIR_NONE); CHECK(!ui.end_cal); }
    s.in.button = false;
    CHECK_EQ(s.app.state, ST_RUN);
    wait(10);
    CHECK(!strcmp(ui.view.title, "Hold in air") && !ui.end_cal);
    cal = CAL_DONE;
    one(DIR_NONE);
    CHECK(!strcmp(ui.view.title, "Gauge is set"));

    cal = CAL_OFF;
    static const char *const say[] = { "Time left", "Press more", "Just right", "Press softer" };
    for (verdict = COACH_NONE; verdict <= COACH_HARD; verdict++) {
        one(DIR_NONE);
        CHECK(!strcmp(ui.view.title, say[verdict]));
        CHECK_EQ(ui.view.tick, verdict == COACH_GOOD);
        CHECK_EQ(ui.view.alarm, verdict == COACH_HARD);
        if (verdict == COACH_GOOD) picture("just-right");
        if (verdict == COACH_HARD) picture("too-hard");
    }
    /* The whole screen blinks twice a second, and only while it lasts. */
    verdict = COACH_HARD;
    int changes = 0, inverted = 0;
    for (int i = 0; i < 4000; i++) {
        bool was = ui.view.inverted;
        one(DIR_NONE);
        changes += was != ui.view.inverted;
        inverted += ui.view.inverted;
    }
    CHECK(changes >= 15 && changes <= 17 && inverted == 2000);
    verdict = COACH_GOOD;
    for (int i = 0; i < 1000; i++) { one(DIR_NONE); CHECK(!ui.view.inverted && !ui.view.alarm); }
}

static void setting_the_motor(void)
{
    begin(WAKE_BUTTON);
    wait(100);
    one(DIR_UP); one(DIR_LEFT);
    CHECK(shows("Set motor", "Swipe up"));
    one(DIR_UP);
    CHECK(ui.ask_speed && !ui.end_speed);
    speed = SPEED_AIR;
    one(DIR_NONE);
    CHECK(shows("Hold in air", "Double tap") && !ui.ask_speed && !ui.end_speed);
    press();
    until_running();
    speed = SPEED_BUSY;
    wait(10);
    CHECK(!strcmp(ui.view.title, "Hold in air") && !ui.end_speed);
    speed = SPEED_DONE;
    one(DIR_NONE);
    CHECK(!strcmp(ui.view.title, "Motor is set"));
    speed = SPEED_FAILED;
    one(DIR_NONE);
    CHECK(!strcmp(ui.view.title, "Motor not set"));
    wait(200);
    speed = SPEED_OFF;
    slips = true;
    one(DIR_NONE);
    CHECK(!strcmp(ui.view.title, "Gear slips"));
    slips = false;
    one(DIR_NONE);
    CHECK(strcmp(ui.view.title, "Gear slips"));
    speed = SPEED_FAILED;
    press();                         /* over: it goes back to rest */
    CHECK(ui.end_speed);
    /* Leaving the page gives up. */
    begin(WAKE_BUTTON);
    wait(100);
    one(DIR_UP); one(DIR_LEFT);
    speed = SPEED_AIR;
    one(DIR_LEFT);
    CHECK(ui.end_speed);
}

/* Touches must not be able to disturb anything that matters. */
static void random_touches(void)
{
    begin(WAKE_BUTTON);
    for (int i = 0; i < 400000; i++) {
        if (rand() % 4000 == 0) s.in.button = !s.in.button;
        one(rand() % 200 ? DIR_NONE : (direction_t)(1 + rand() % 4));
        CHECK(s.app.level < LEVELS);
        CHECK(s.app.session_ms <= CFG_SESSION_MAX_MS);
        CHECK(!s.guard.tripped);
        if (s.app.state == ST_SLEEP && !ui.view.on) { settings_t keep = set; begin(WAKE_BUTTON); set = keep; settings_apply(&set, &s.app); }
    }
}

void test_ui(const char *pictures)
{
    folder = pictures;
    RUN(letters);
    RUN(pieces_for_the_display);
    RUN(a_normal_session);
    RUN(stopped_early);
    RUN(the_menu);
    RUN(problems_and_charging);
    RUN(after_brushing_the_phone_can_read);
    RUN(problems_are_remembered);
    RUN(pairing);
    RUN(coaching);
    RUN(setting_the_motor);
    RUN(every_text_fits);
    RUN(random_touches);
}
