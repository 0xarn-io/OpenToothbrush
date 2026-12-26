/* ESP8684H4X (ESP32-C2) version. NOT YET RUN ON HARDWARE.
 *
 * One task runs core/ every millisecond, as on the simple board. Between uses the chip
 * is in light sleep: it keeps its memory, and a touch or the dock wakes it.
 * Deep sleep forgets everything and starts through app_main() again. */
#include "analog.h"
#include "app.h"
#include "board.h"
#include "bus.h"
#include "config.h"
#include "display.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "gauge.h"
#include "link.h"
#include "motor.h"
#include "radio.h"
#include "readings.h"
#include "sense.h"
#include "speed.h"
#include "store.h"
#include "temperature.h"
#include "touchpad.h"
#include "ui.h"

#define WATCHDOG_MS 500
#define PRESS_MS    (CFG_BTN_MS + 15u) /* core/ expects a button, so a start is a press this long */

#define MINUTE_US (60ull * 1000000u)  /* asleep, look at the touch chip once a minute */
#define CELL_CHECK 60                /* and at the cell once an hour */
#define DEEP_CHECK_US (30 * MINUTE_US) /* each look costs a whole start here */

static const char *TAG = "control";
static settings_t settings;
static bool locked; /* travel lock */
static touch_t touch;
static bool unsaved, new_calibration, new_trim;
static coach_t coach;
static speed_t speed;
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
    gpio_set_level(PIN_CHG_OFF, 0);
    gpio_config_t out = { .pin_bit_mask = BIT64(PIN_CHG_OFF), .mode = GPIO_MODE_OUTPUT };
    ESP_ERROR_CHECK(gpio_config(&out));
    gpio_config_t in = { .pin_bit_mask = BIT64(PIN_DOCK_N), .mode = GPIO_MODE_INPUT };
    ESP_ERROR_CHECK(gpio_config(&in));
    /* Without this, pins let go in light sleep, and the charger would switch on. */
    static const gpio_num_t keep[] = { PIN_DOCK_N, PIN_IN1, PIN_IN2, PIN_AWAKE, PIN_CHG_OFF };
    for (unsigned i = 0; i < sizeof keep / sizeof keep[0]; i++)
        ESP_ERROR_CHECK(gpio_sleep_sel_dis(keep[i]));
}

/* The motor is off and the display dark. Every other pin lets go: the board's resistors
 * keep the bridge off, and the charger has no input away from the dock. */
static void deep_sleep(void)
{
    ESP_ERROR_CHECK(esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL));
    ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(
        BIT64(PIN_DOCK_N) | BIT64(PIN_TOUCH_N), ESP_GPIO_WAKEUP_GPIO_LOW));
    ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(DEEP_CHECK_US));
    esp_deep_sleep_start(); /* wakes at once if a pin is low already */
}

/* Returns when the user or the dock wants something. */
static wake_t sleep_until_wanted(void)
{
    display_sleep();
    gauge_sleep();
    temperature_sleep();
    motor_asleep();
    bool was_docked = docked();
    uint16_t cell_mv = rest_mv;
    /* On the dock, charging stays off while nobody is watching. */
    gpio_set_level(PIN_CHG_OFF, was_docked);
    watchdog_stop();
    touchpad_sleep();
    ESP_ERROR_CHECK(gpio_wakeup_enable(PIN_DOCK_N, was_docked ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL));
    ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup());

    uint32_t minutes = 0;
    while (!touchpad_wanted() && docked() == was_docked) {
        if (touchpad_armed() && ((locked && !was_docked) || settings_deep_sleep(&settings, was_docked, cell_mv)))
            deep_sleep();
        esp_sleep_enable_timer_wakeup(MINUTE_US);
        esp_light_sleep_start(); /* refused if something changed just now; the loop sees it */
        esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
        if (!(esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_TIMER))) continue;
        touchpad_check();
        if (!was_docked && ++minutes % CELL_CHECK == 0) cell_mv = analog_cell_mv();
    }
    bool dock_changed = docked() != was_docked;
    touchpad_wake();
    if (dock_changed && !was_docked) touchpad_restart(); /* a way out if it hangs */
    touch_init(&touch, false);
    temperature_wake();
    gauge_wake();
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
 * has finished. False: a start or the dock came in that time, so start again at once. */
static bool run(wake_t *wake, bool *press)
{
    static app_t app;
    static ui_t ui;
    readings_t r = { .temp_c = TEMP_INVALID };
    charge_watch_t charge = { 0 };
    in_t in = { 0 };
    out_t out = { 0 };
    bool dock_at_sleep = false;
    uint32_t press_ms = *press ? PRESS_MS : 0;

    ui_init(&ui, locked);
    radio_set_pairing(PAIR_NONE); /* forget how the last try ended */
    app_init(&app, *wake);
    settings_apply(&settings, &app);
    app_set_trim(&app, speed.trim);
    analog_restart();
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        in.adc_ok = in.i_fresh = analog_read(&r, speed_busy(&speed));
        in.adc_ready = analog_ready();
        touch_sample_t t;
        bool is_new = touchpad_read(&t);
        touch_update(&touch, is_new ? &t : NULL, app.state == ST_RUN);
        if (touch.restart) touchpad_restart();
        bool start = touch.start && !ui.locked;
        if (start) press_ms = PRESS_MS;
        in.guard_trip = motor_guard_tripped();
        in.dock = docked();
        in.button = press_ms > 0;
        if (press_ms) press_ms--;
        in.hold_off = touch.stop || ui.locked;
        r.temp_c = temperature_read();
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
        new_calibration |= coach_step(&coach, &app, &settings, &g, touch.active);
        if (speed_step(&speed, &app, r.fast_uv, r.even)) {
            new_trim = true;
            new_calibration |= coach_set_air(&coach, speed.air_ma);
        }
        app_set_trim(&app, speed.trim);
        app_set_dip(&app, coach_dip(&coach) && !speed_busy(&speed));

        ui_in_t u = { .dir = touch.dir, .moved = touch.active, .full = in.chg_done };
        u.pair = radio_pairing(&u.code);
        u.gauge = coach_gauge_ok(&coach);
        u.coach = coach.state;
        u.cal = coach.step;
        u.speed = speed.step;
        u.slips = speed_slips(&speed);
        u.touch = touch.state;
        unsaved |= ui_step(&ui, &app, &settings, &u);
        if (ui.locked != locked) {
            locked = ui.locked;
            store_save_lock(locked);
        }
        if (ui.end_cal) coach_cal_cancel(&coach);
        if (ui.ask_cal) coach_cal_push(&coach);
        if (ui.end_speed) speed_cancel(&speed);
        if (ui.ask_speed) speed_push(&speed);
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
        if (new_trim && app.state != ST_RUN) {
            store_save_motor(&(motor_store_t){ .trim = speed.trim, .air_ma = speed.air_ma });
            new_trim = false;
        }
        if (!out.sleep) {
            dock_at_sleep = in.dock;
        } else if (press_ms) { /* also if core/ fell asleep in the middle of it */
            *wake = WAKE_BUTTON;
            *press = true;
            return false;
        } else if (in.dock != dock_at_sleep) {
            *wake = WAKE_DOCK;
            *press = false;
            return false;
        } else if (!touch.active && !ui.view.on && radio_is_off() && touchpad_settled()) {
            rest_mv = app.batt_mv;
            return true;
        }
    }
}

static void control(void *arg)
{
    (void)arg;
    wake_t wake = reset_reason();
    bool press = false, deep = esp_reset_reason() == ESP_RST_DEEPSLEEP;
    store_load(&settings);
    locked = store_load_lock();
    store_load_record(&record);
    calibration_t c;
    store_load_calibration(&c);
    coach_init(&coach, &c);
    motor_store_t m;
    store_load_motor(&m);
    speed_init(&speed, m.trim, m.air_ma);
    radio_init();
    analog_init();
    temperature_init();
    i2c_master_bus_handle_t bus = bus_init();
    touchpad_init(bus, deep);
    touch_init(&touch, !deep);
    display_init(bus);
    gauge_init(bus);
    motor_init(xTaskGetCurrentTaskHandle());
    /* Only time for a look at the touch chip? Then stay dark. */
    bool look = deep && !(esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_GPIO)) && !docked();
    for (int ms = 0; look && ms < 3000 && !touchpad_settled(); ms += 10) vTaskDelay(pdMS_TO_TICKS(10));
    if (look) rest_mv = analog_cell_mv();
    watchdog_start();
    motor_awake();
    if (look) wake = sleep_until_wanted();
    for (;;) {
        if (!run(&wake, &press)) {
            /* A new start resets the guard, as waking up does. */
            motor_asleep();
            motor_awake();
            continue;
        }
        wake = sleep_until_wanted();
        press = false;
        ESP_LOGI(TAG, "awake: %s", wake == WAKE_DOCK ? "dock" : "touch");
    }
}

void app_main(void)
{
    motor_pins_safe();
    pins_init();
    BaseType_t made = xTaskCreate(control, "control", 4096, NULL, configMAX_PRIORITIES - 2, NULL);
    assert(made == pdPASS);
}
