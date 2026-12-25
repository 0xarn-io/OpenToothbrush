/* ESP8684H4X (ESP32-C2) version. NOT YET RUN ON HARDWARE.
 *
 * One task runs core/ every millisecond, as on the simple board. Between uses the chip
 * is in light sleep: it keeps its memory, and the joystick sensor or the dock wakes it.
 * Deep sleep forgets everything and starts through app_main() again. */
#include "analog.h"
#include "app.h"
#include "board.h"
#include "config.h"
#include "display.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "gauge.h"
#include "light.h"
#include "link.h"
#include "motor.h"
#include "radio.h"
#include "readings.h"
#include "sense.h"
#include "sensor.h"
#include "store.h"
#include "ui.h"

#define WATCHDOG_MS 500
#define PRESS_MS    (CFG_BTN_MS + 15u) /* a press that woke the chip counts for at least this long */
#define BLIND_SLEEP_US 1000000         /* sensor not answering: look again every second */

#define CELL_CHECK_US (3600ull * 1000000u) /* asleep, look at the cell once an hour */

static const char *TAG = "control";
static settings_t settings;
static bool unsaved, new_calibration;
static coach_t coach;
static link_t phone_link;
static record_t record;
static int64_t session_end_us = -1; /* -1: before the last reset */
static uint16_t rest_mv;    /* cell voltage when it last went to sleep */

static bool docked(void) { return !gpio_get_level(PIN_DOCK_N); }

static void watchdog_start(void)
{
    esp_task_wdt_config_t c = { .timeout_ms = WATCHDOG_MS, .trigger_panic = true };
    ESP_ERROR_CHECK(esp_task_wdt_init(&c));
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
}

/* It would count the time asleep. */
static void watchdog_stop(void)
{
    ESP_ERROR_CHECK(esp_task_wdt_delete(NULL));
    ESP_ERROR_CHECK(esp_task_wdt_deinit());
}

static wake_t reset_reason(void)
{
    switch (esp_reset_reason()) {
    case ESP_RST_PANIC: case ESP_RST_INT_WDT: case ESP_RST_TASK_WDT: case ESP_RST_WDT:
        return WAKE_WATCHDOG;
    case ESP_RST_DEEPSLEEP:
        return docked() ? WAKE_DOCK : WAKE_BUTTON;
    default:
        return WAKE_POWER_ON;
    }
}

static void pins_init(void)
{
    ESP_ERROR_CHECK(gpio_hold_dis(PIN_SCREEN_RST)); /* held through deep sleep */
    gpio_set_level(PIN_CHG_OFF, 0);
    gpio_set_level(PIN_SCREEN_RST, 0); /* display.c ends the reset */
    gpio_config_t out = { .pin_bit_mask = BIT64(PIN_CHG_OFF) | BIT64(PIN_SCREEN_RST), .mode = GPIO_MODE_OUTPUT };
    ESP_ERROR_CHECK(gpio_config(&out));
    gpio_config_t in = { .pin_bit_mask = BIT64(PIN_DOCK_N) | BIT64(PIN_JOY_N), .mode = GPIO_MODE_INPUT };
    ESP_ERROR_CHECK(gpio_config(&in));
    /* Without this, pins let go in light sleep, and the charger would switch on. */
    static const gpio_num_t keep[] = { PIN_SCREEN_RST, PIN_DOCK_N, PIN_JOY_N, PIN_IN1, PIN_IN2,
                                       PIN_AWAKE, PIN_CHG_OFF };
    for (unsigned i = 0; i < sizeof keep / sizeof keep[0]; i++)
        ESP_ERROR_CHECK(gpio_sleep_sel_dis(keep[i]));
}

/* The motor is off and the display dark. Every other pin lets go: the board's resistors
 * keep the bridge off, and the charger has no input away from the dock. */
static void deep_sleep(void)
{
    ESP_ERROR_CHECK(gpio_hold_en(PIN_SCREEN_RST)); /* keep it asleep, not in reset */
    ESP_ERROR_CHECK(esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL));
    ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(
        BIT64(PIN_DOCK_N) | BIT64(PIN_JOY_N), ESP_GPIO_WAKEUP_GPIO_LOW));
    esp_deep_sleep_start(); /* wakes at once if a pin is low already */
}

/* Returns when the user or the dock wants something. */
static wake_t sleep_until_wanted(bool *press)
{
    display_sleep();
    light_sleep();
    gauge_sleep();
    bool was_docked = docked(), can_wake = sensor_sleep();
    motor_asleep();
    /* On the dock, charging stays off while nobody is watching. */
    gpio_set_level(PIN_CHG_OFF, was_docked);
    watchdog_stop();

    ESP_ERROR_CHECK(gpio_wakeup_enable(PIN_DOCK_N, was_docked ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL));
    if (can_wake) ESP_ERROR_CHECK(gpio_wakeup_enable(PIN_JOY_N, GPIO_INTR_LOW_LEVEL));
    else gpio_wakeup_disable(PIN_JOY_N);
    ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup());

    if (can_wake && settings_deep_sleep(&settings, was_docked, rest_mv)) deep_sleep();
    while (docked() == was_docked && !(can_wake && !gpio_get_level(PIN_JOY_N))) {
        if (!can_wake) {
            esp_sleep_enable_timer_wakeup(BLIND_SLEEP_US);
            esp_light_sleep_start();
            esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
            if (sensor_answers()) break; /* wake up fully, to learn its resting level */
        } else {
            /* Refused if a wake-up is already waiting; the loop condition sees it. */
            if (!was_docked) esp_sleep_enable_timer_wakeup(CELL_CHECK_US);
            esp_light_sleep_start();
            if (was_docked) continue;
            esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
            if (settings_deep_sleep(&settings, docked(), analog_cell_mv())
                && gpio_get_level(PIN_JOY_N)) deep_sleep();
        }
    }
    bool dock_changed = docked() != was_docked;
    *press = sensor_wake();
    gauge_wake();
    light_wake();
    watchdog_start();
    motor_awake();
    return dock_changed ? WAKE_DOCK : WAKE_BUTTON;
}

/* Bluetooth, once in every step. */
static void phone(const app_t *app, const ui_t *ui)
{
    static uint8_t every;
    uint32_t sessions = record.count;
    if (link_step(&phone_link, app, &record)) {
        if (record.count != sessions) session_end_us = esp_timer_get_time();
        store_save_record(&record); /* the motor is off: a session or fault has just ended it */
    }
    if (ui->ask_pair) {
        link_pair(&phone_link);
        radio_set_pairing(PAIR_WAITING);
    }
    uint32_t code;
    if (phone_link.pair_ms && radio_pairing(&code) == PAIR_DONE) link_paired(&phone_link);
    radio_want(link_radio(&phone_link, app, &settings));
    if (++every == 0) {
        uint8_t report[REPORT_BYTES];
        uint32_t age = session_end_us < 0 ? AGE_UNKNOWN
                     : (uint32_t)((esp_timer_get_time() - session_end_us) / 1000000);
        link_report(report, &record, ui->bars, (uint8_t)settings_value(&settings, SET_SPEED), age);
        radio_report(report);
    }
}

/* From waking up until there is nothing left to do. The display can stay on after core/
 * has finished. False: a press or the dock came in that time, so start again at once. */
static bool run(wake_t *wake, bool *press)
{
    static app_t app;
    static ui_t ui;
    readings_t r = { .temp_c = TEMP_INVALID };
    charge_watch_t charge = { 0 };
    in_t in = { 0 };
    out_t out = { 0 };
    bool seen = false, was_pressed = false, dock_at_sleep = false;

    ui_init(&ui);
    radio_set_pairing(PAIR_NONE); /* forget how the last try ended */
    app_init(&app, *wake);
    settings_apply(&settings, &app);
    analog_restart();
    for (uint32_t ms = 0;; ms++) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        sensor_t s;
        sensor_read(&s);
        seen |= s.ok;
        in.adc_ok = in.i_fresh = analog_read(&r);
        in.adc_ready = analog_ready() && seen;
        in.guard_trip = motor_guard_tripped();
        in.dock = docked();
        in.button = s.pressed || (*press && ms < PRESS_MS);
        r.temp_c = s.temp_c;
        readings_to_inputs(&r, &in);
        charge_watch(&charge, in.dock, out.charge_inhibit, r.cell_mv);
        in.chg_done = in.dock && charge.done;
        in.chg_active = in.dock && !charge.done;

        app_step(&app, &in, &out);
        motor_write(&out.drive);
        gpio_set_level(PIN_CHG_OFF, out.charge_inhibit);
        motor_checkin();
        ESP_ERROR_CHECK(esp_task_wdt_reset());

        gauge_t g;
        gauge_read(&g);
        new_calibration |= coach_step(&coach, &app, &settings, &g, s.moved);
        light_show(coach_light(coach.state, ms));

        ui_in_t u = { .dir = sensor_direction(), .moved = s.moved, .full = in.chg_done };
        u.pair = radio_pairing(&u.code);
        u.gauge = coach_gauge_ok(&coach);
        u.coach = coach.state;
        u.cal = coach.step;
        unsaved |= ui_step(&ui, &app, &settings, &u);
        if (ui.end_cal) coach_cal_cancel(&coach);
        if (ui.ask_cal) coach_cal_push(&coach);
        phone(&app, &ui);
        display_show(&ui.view);
        if (unsaved && app.state != ST_RUN) {
            store_save(&settings);
            unsaved = false;
        }
        if (new_calibration && app.state != ST_RUN) {
            store_save_calibration(&coach.cal);
            new_calibration = false;
        }
        if (!out.sleep) {
            dock_at_sleep = in.dock;
        } else if (s.pressed && !was_pressed) {
            *wake = WAKE_BUTTON;
            *press = true;
            return false;
        } else if (in.dock != dock_at_sleep) {
            *wake = WAKE_DOCK;
            *press = false;
            return false;
        } else if (!s.moved && !ui.view.on && radio_is_off()) {
            rest_mv = app.batt_mv;
            return true;
        }
        was_pressed = s.pressed;
    }
}

static void control(void *arg)
{
    (void)arg;
    wake_t wake = reset_reason();
    bool press;
    store_load(&settings);
    store_load_record(&record);
    calibration_t c;
    store_load_calibration(&c);
    coach_init(&coach, &c);
    light_init();
    radio_init();
    analog_init();
    i2c_master_bus_handle_t bus = sensor_init(esp_reset_reason() == ESP_RST_DEEPSLEEP, &press);
    display_init(bus);
    gauge_init(bus);
    motor_init(xTaskGetCurrentTaskHandle());
    watchdog_start();
    motor_awake();
    for (;;) {
        if (!run(&wake, &press)) {
            /* A new start resets the guard, as waking up does. */
            motor_asleep();
            motor_awake();
            continue;
        }
        wake = sleep_until_wanted(&press);
        ESP_LOGI(TAG, "awake: %s", wake == WAKE_DOCK ? "dock" : press ? "press" : "joystick");
    }
}

void app_main(void)
{
    motor_pins_safe();
    pins_init();
    BaseType_t made = xTaskCreate(control, "control", 4096, NULL, configMAX_PRIORITIES - 2, NULL);
    assert(made == pdPASS);
}
