#include "ui.h"
#include "config.h"
#include <stdio.h>
#include <string.h>

#define NOTE_MS 1500u
#define LOCKING_MS 2000u /* how long the screen says that it is locked now */
#define UNLOCK_MS 3000u
#define BLINK_MS 500u /* a whole blink. Not faster: more than 3 flashes a second can trigger seizures */
#define CAL_PATIENCE_MS 60000u /* for finding the kitchen scale */

enum { PAIR_PHONE = SET_COUNT, TRAVEL_LOCK, SET_MOTOR, CALIBRATE }; /* actions, not settings */
/* The last ones are only there with a strain gauge. */
static const uint8_t menu[] = { SET_SPEED, SET_SESSION, SET_SCREEN, SET_BLUETOOTH, PAIR_PHONE, TRAVEL_LOCK, SET_DEEP_SLEEP, SET_MOTOR,
                                SET_DIPS, SET_LEAST, SET_MOST, CALIBRATE };
#define GAUGE_ITEMS 4
#define PAIR_TITLE "Pair phone"
#define LOCK_TITLE "Travel lock"
#define CAL_TITLE "Set gauge"
#define MOTOR_TITLE "Set motor"
#define MENU_COUNT ((int)sizeof menu)

static const char *const fault_text[] = {
    [FAULT_NONE] = "",
    [FAULT_BATTERY_EMPTY] = "Needs charge",
    [FAULT_CARTRIDGE] = "Check drive",
    [FAULT_OVERCURRENT] = "Motor jammed",
    [FAULT_MOTOR_OPEN] = "Motor not found",
    [FAULT_TEMPERATURE] = "Too hot or cold",
    [FAULT_SENSOR] = "Sensor failed",
    [FAULT_BATTERY_OVER] = "Cell too full",
    [FAULT_CHARGE_TIME] = "Charge failed",
    [FAULT_INTERNAL] = "Had to reset",
};

/* A LiFePO4 cell stays near 3.3 V for most of its charge, so this is coarse. MEASURE. */
uint8_t ui_bars(uint16_t mv)
{
    static const uint16_t at[BARS] = { NEARLY_EMPTY_MV, CFG_BATT_LOW_MV + 50u, 3270, 3310 };
    uint8_t n = 0;
    while (n < BARS && mv >= at[n]) n++;
    return n;
}

void ui_init(ui_t *ui, bool locked) { *ui = (ui_t){ .before = ST_BOOT, .locked = locked }; }

static void put(char *to, const char *text) { snprintf(to, 17, "%s", text); }
static void put_time(char *to, uint32_t ms)
{
    unsigned s = (unsigned)(ms / 1000u) % 6000u;
    snprintf(to, 17, "%u:%02u", s / 60u, s % 60u);
}

static bool user(ui_t *ui, app_t *a, settings_t *s, direction_t dir)
{
    if (dir == DIR_NONE) return false;
    int step = dir == DIR_UP || dir == DIR_RIGHT ? 1 : -1;
    bool vertical = dir == DIR_UP || dir == DIR_DOWN, changed = false;

    if (a->state == ST_RUN) {
        if (!vertical) return false;
        changed = settings_step(s, SET_SPEED, step);
        ui->note_ms = NOTE_MS; /* also at the end of the range, to show that it is the end */
    } else if (!ui->menu) {
        ui->menu = true;       /* the first movement only opens it */
        ui->item = 0;
    } else if (vertical && menu[ui->item] == PAIR_PHONE) {
        ui->ask_pair = dir == DIR_UP && settings_value(s, SET_BLUETOOTH) != BT_OFF;
    } else if (vertical && menu[ui->item] == TRAVEL_LOCK) {
        ui->locked = dir == DIR_UP;
        ui->note_ms = LOCKING_MS;
    } else if (vertical && menu[ui->item] == SET_MOTOR) {
        ui->ask_speed = dir == DIR_UP;
        ui->end_speed = dir == DIR_DOWN;
    } else if (vertical && menu[ui->item] == CALIBRATE) {
        ui->ask_cal = dir == DIR_UP;
        ui->end_cal = dir == DIR_DOWN;
    } else if (vertical) {
        changed = settings_step(s, menu[ui->item], step);
    } else {
        ui->item = (uint8_t)((ui->item + ui->items + step) % ui->items);
    }
    if (changed) settings_apply(s, a);
    return changed;
}

static void show_pairing(view_t *v, const settings_t *s, const ui_in_t *in)
{
    put(v->title, PAIR_TITLE);
    switch (in->pair) {
    case PAIR_WAITING: put(v->main, "Wait"); break;
    case PAIR_CODE:
        put(v->title, "Phone code");
        snprintf(v->main, sizeof v->main, "%06u", (unsigned)(in->code % 1000000u));
        break;
    case PAIR_DONE: put(v->main, "Paired"); break;
    case PAIR_FAILED: put(v->main, "Failed"); break;
    default: put(v->main, settings_value(s, SET_BLUETOOTH) == BT_OFF ? "Blue tooth off" : "Swipe up"); break;
    }
}

static void show_calibration(view_t *v, const ui_in_t *in)
{
    put(v->title, CAL_TITLE);
    switch (in->cal) {
    case CAL_ZERO: put(v->title, "Don't touch"); put(v->main, "Swipe up"); break;
    case CAL_LOAD: put(v->title, "Press 200 g"); put(v->main, "Swipe up"); break;
    case CAL_ZERO_BUSY: case CAL_LOAD_BUSY: put(v->title, "Hold still"); put(v->main, "Wait"); break;
    case CAL_AIR: put(v->title, "Hold in air"); put(v->main, "Double tap"); break;
    case CAL_DONE: put(v->main, "Done"); break;
    case CAL_FAILED: put(v->main, "Failed"); break;
    default: put(v->main, "Swipe up"); break;
    }
}

static void show_motor(view_t *v, speed_step_t step)
{
    put(v->title, step == SPEED_AIR ? "Hold in air" : MOTOR_TITLE);
    put(v->main, step == SPEED_AIR ? "Double tap" : step == SPEED_DONE ? "Done" : step == SPEED_FAILED ? "Failed" : "Swipe up");
}

/* While brushing. */
static const char *advice(const ui_t *ui, const app_t *a, const ui_in_t *in)
{
    if (in->touch == TOUCH_LIFT) return "Lift thumb";
    if (ui->note_ms) return "Speed";
    if (in->cal == CAL_AIR || in->speed == SPEED_AIR || in->speed == SPEED_BUSY) return "Hold in air";
    if (in->speed == SPEED_DONE) return "Motor is set";
    if (in->speed == SPEED_FAILED) return "Motor not set";
    if (in->cal == CAL_DONE) return "Gauge is set";
    if (in->cal == CAL_FAILED) return "Gauge failed";
    if (in->slips) return "Gear slips";
    if (a->pressing || in->coach == COACH_HARD) return "Press softer";
    if (a->low_batt) return "Charge soon";
    return in->coach == COACH_LIGHT ? "Press more" : in->coach == COACH_GOOD ? "Just right" : "Time left";
}

static void show(ui_t *ui, const app_t *a, const settings_t *s, const ui_in_t *in)
{
    bool full = in->full;
    view_t *v = &ui->view;
    *v = (view_t){ .on = true, .bars = ui->bars };

    v->menu = ui->menu;
    v->item = ui->menu ? ui->item : 0;
    v->items = ui->menu ? ui->items : 0;
    if (ui->menu && menu[ui->item] == PAIR_PHONE) { show_pairing(v, s, in); return; }
    if (ui->menu && menu[ui->item] == SET_MOTOR) { show_motor(v, in->speed); return; }
    if (ui->menu && menu[ui->item] == CALIBRATE) { show_calibration(v, in); return; }
    if (ui->menu && menu[ui->item] == TRAVEL_LOCK) { put(v->title, LOCK_TITLE); put(v->main, "Swipe up"); return; }
    if (ui->menu) {
        const setting_def_t *d = &setting_defs[menu[ui->item]];
        put(v->title, d->name);
        put(v->main, d->option[s->chosen[menu[ui->item]]]);
        return;
    }
    switch (a->state) {
    case ST_RUN:
        put(v->title, advice(ui, a, in));
        if (ui->note_ms) put(v->main, setting_defs[SET_SPEED].option[a->level]);
        else put_time(v->main, a->session_ms - a->t + 999u);
        v->tick = in->coach == COACH_GOOD;
        v->alarm = ui->hard_ms && !ui->note_ms && in->touch != TOUCH_LIFT;
        v->inverted = v->alarm && ui->hard_ms % BLINK_MS < BLINK_MS / 2;
        v->progress = (uint8_t)(a->t * 100u / a->session_ms);
        break;
    case ST_CHARGE:
        /* The voltage says little during a charge, so no level is shown. */
        put(v->title, a->charge_hold && !full ? "Too hot or cold" : "Charge pad");
        put(v->main, full ? "Full" : a->charge_hold ? "Wait" : "Not full yet");
        v->bars = full ? BARS : NO_BATTERY;
        break;
    default:
        if (in->touch == TOUCH_LOST) {
            put(v->title, "Touch");
            put(v->main, "Not working");
        } else if (in->touch == TOUCH_LIFT) {
            put(v->title, "Ended");
            put(v->main, "Lift thumb");
        } else if (ui->fault) {
            snprintf(v->title, sizeof v->title, "Error %u", (unsigned)ui->fault % 100u);
            put(v->main, fault_text[ui->fault]);
        } else if (ui->last_run_ms) {
            put(v->title, ui->finished ? "All done" : "Ended");
            put_time(v->main, ui->last_run_ms + 500u);
        } else {
            put(v->title, a->low_batt || ui->bars == 0 ? "Charge soon" : "Hello");
            put(v->main, "Double tap");
        }
    }
}

/* Dark, so that touches in a bag use little. True: still locked. */
static bool locked(ui_t *ui, const app_t *a, direction_t dir)
{
    if (a->state == ST_CHARGE || (dir == DIR_LEFT && ui->unlock_ms)) {
        ui_init(ui, false);
        return false;
    }
    if (dir) ui->unlock_ms = dir == DIR_RIGHT ? UNLOCK_MS : 0;
    else if (ui->unlock_ms) ui->unlock_ms--;
    if (dir) ui->note_ms = 0;
    else if (ui->note_ms) ui->note_ms--;
    ui->view = (view_t){ .on = ui->unlock_ms || ui->note_ms, .bars = NO_BATTERY };
    put(ui->view.title, ui->unlock_ms ? "Locked" : LOCK_TITLE);
    put(ui->view.main, ui->unlock_ms ? "Swipe left" : "On");
    ui->before = a->state;
    return true;
}

bool ui_step(ui_t *ui, app_t *a, settings_t *s, const ui_in_t *in)
{
    ui->ask_pair = ui->ask_cal = ui->end_cal = ui->ask_speed = ui->end_speed = false;
    direction_t dir = in->dir;
    if (ui->locked) {
        if (locked(ui, a, dir)) return false;
        dir = DIR_NONE;
    }
    ui->items = (uint8_t)(in->gauge ? MENU_COUNT : MENU_COUNT - GAUGE_ITEMS);
    if (ui->item >= ui->items) ui->item = 0;
    bool changed = user(ui, a, s, dir);
    if (ui->locked) {
        ui->menu = false;
        ui->end_cal = in->cal != CAL_OFF;
        ui->end_speed = in->speed != SPEED_OFF;
        locked(ui, a, DIR_NONE);
        return changed;
    }
    bool new_state = a->state != ui->before;

    if (a->state == ST_FAULT) ui->fault = a->fault;
    else if (a->state == ST_RUN || a->state == ST_CHARGE) ui->fault = FAULT_NONE;

    if (a->state == ST_RUN) {
        ui->last_run_ms = a->t;
        ui->finished = false;
        ui->menu = false;
    } else if (ui->before == ST_RUN) {
        ui->finished = a->state == ST_IDLE && ui->last_run_ms + 1u >= a->session_ms;
        ui->note_ms = 0;
    } else if ((a->state == ST_IDLE || a->state == ST_SLEEP) && a->batt_mv
               && (a->off_ms > 1000u || !ui->last_run_ms)) {
        ui->bars = ui_bars(a->batt_mv); /* only while the cell is at rest */
    }
    if (a->state == ST_FAULT || a->state == ST_CHARGE) ui->menu &= !new_state;

    /* Going to sleep isn't news. */
    bool pairing = ui->menu && (in->pair == PAIR_WAITING || in->pair == PAIR_CODE);
    bool calibrating = ui->menu && menu[ui->item] == CALIBRATE && in->cal > CAL_OFF && in->cal < CAL_DONE;
    if (!calibrating && in->cal != CAL_OFF && !(ui->menu && menu[ui->item] == CALIBRATE) && a->state != ST_RUN) ui->end_cal = true;
    if (in->speed != SPEED_OFF && !(ui->menu && menu[ui->item] == SET_MOTOR) && a->state != ST_RUN) ui->end_speed = true;
    if (in->dir || in->moved || pairing || (new_state && a->state != ST_SLEEP)) ui->quiet_ms = 0;
    else if (ui->quiet_ms < UINT32_MAX) ui->quiet_ms++;
    if (ui->note_ms) ui->note_ms--;
    ui->before = a->state;

    bool on = a->state == ST_RUN || a->state == ST_FAULT
           || ui->quiet_ms < (calibrating ? CAL_PATIENCE_MS : settings_value(s, SET_SCREEN));
    ui->hard_ms = a->state == ST_RUN && in->coach == COACH_HARD ? ui->hard_ms + 1u : 0;
    if (on) {
        show(ui, a, s, in);
    } else {
        ui->menu = false;
        ui->view = (view_t){ 0 };
    }
    return changed;
}

static void battery(screen_t *s, int x, int y, uint8_t bars)
{
    screen_fill(s, x, y, 31, 1);
    screen_fill(s, x, y + 12, 31, 1);
    screen_fill(s, x, y, 1, 13);
    screen_fill(s, x + 30, y, 1, 13);
    screen_fill(s, x + 31, y + 4, 2, 5);
    for (int i = 0; i < bars; i++) screen_fill(s, x + 2 + 7 * i, y + 2, 6, 9);
}

/* A time, or the pairing code in two rows of three. */
static void digits(screen_t *s, int y, const char *text)
{
    enum { GAP = 3, COLON = 4, STEP = DIGIT_W + GAP };
    if (strchr(text, ':')) {
        int x = (SCREEN_W - ((int)strlen(text) - 1) * STEP - COLON) / 2;
        for (; *text; text++) {
            if (*text == ':') {
                screen_fill(s, x, y + 9, COLON, 4);
                screen_fill(s, x, y + DIGIT_H - 13, COLON, 4);
                x += COLON + GAP;
            } else {
                screen_digit(s, x, y, *text - '0');
                x += STEP;
            }
        }
        return;
    }
    for (int i = 0; text[i]; i++) screen_digit(s, 3 + i % 3 * STEP, y + i / 3 * (DIGIT_H + 5), text[i] - '0');
}

void ui_draw(const view_t *v, screen_t *s)
{
    screen_clear(s);
    if (!v->on) return;
    bool brushing = v->progress || strchr(v->main, ':');
    int y = 0;
    if (v->bars != NO_BATTERY && !v->menu) { battery(s, 0, 0, v->bars); y = 18; }
    if (v->tick) screen_tick(s, SCREEN_W - 17, 0);
    y += (v->alarm ? 25 : 17) * screen_words(s, y, v->alarm, v->title) + 4;
    if (v->main[strspn(v->main, "0123456789:")]) screen_words(s, y, true, v->main);
    else digits(s, brushing ? 78 : y, v->main);
    if (v->menu) {
        for (int i = 0; i < v->items; i++) /* which of the settings this is */
            screen_fill(s, i * 5, i == v->item ? 123 : 126, 4, i == v->item ? 5 : 2);
    } else if (v->progress) {
        screen_fill(s, 0, 123, SCREEN_W * v->progress / 100, 5);
    }
}
