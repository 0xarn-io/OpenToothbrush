#include "touchpad.h"
#include "board.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "store.h"

#define ADDRESS   0x20 /* ADDR_SEL to ground */
#define I2C_MS    5
#define PERIOD_MS 20
#define START_MS  1000 /* it needs about 250 */
#define SAVE_MS   2500 /* and about 1300 to store its settings */
#define FAILURES  5    /* readings in a row */
#define BAD_PADS  25

/* Registers, from the MTCH2120 datasheet, DS40002613E. Its CRC isn't used: by the errata there it can't be trusted. */
#define DEVID     0x0000
#define IS_MTCH2120 0x0B
#define DEVSTA    0x0100
#define SAVE_FAILED 0x02 /* in its second byte */
#define SIGNAL    0x0200
#define REFERENCE 0x0300
#define SENSTATE  0x0400
#define IN_DETECT 0x80
#define SENCTRL   0x0E00
#define PAD_ON    0x01
#define LOW_POWER 0x80
#define CSD       0x0F00
#define THRESHOLD 0x1200
#define DEVCTRL   0x1F00
#define LUMPCONF0 0x2000
#define GPIO_PIN  0x2100
#define GPIO_DIR  0x2108
#define GPIO_OUT  0x2110
/* Easy tune, autotune, frequency hopping, watchdog and brown-out reset as delivered, plus the
 * driven shield, on its own pin and on every pad that isn't being measured. */
#define DEV_AWAKE  (0x07D0 | 0x08 | 0x04) /* 0x04: the single pads stay adjusted while asleep */
#define DEV_ASLEEP (DEV_AWAKE | 0x02)
#define DEV_CAL    0x01
#define DEV_SAVE   0x1000

/* The board's wiring. */
static const uint8_t channel[PADS] = { [PAD_UP] = 0, [PAD_DOWN] = 2, [PAD_LEFT] = 3, [PAD_RIGHT] = 4, [PAD_MID] = 5 };
#define CHANNELS 6  /* up to the last one used */
#define LUMP     12 /* all pads together: the only one watched while asleep */
/* Channels that aren't connected: outputs, driven low, against noise. The chip's own GPIO12 is tied to ground on
 * the board, so it must never become an output that is high; it stays disabled. */
#define UNUSED   (1u << 1 | 1u << 6 | 1u << 7 | 1u << 8 | 1u << 9 | 1u << 10)

/* Change VERSION with anything the chip has to store, thresholds included. */
#define VERSION 3
/* Extra time for the pads to charge through their 100k: six more clocks of 1 us for each step. MEASURE: tune it
 * down from 30, as the datasheet says (3.3.5). One channel takes (30 + 6 * 15 + 15) * 16 us = 2.2 ms, so all six
 * fit in the 20 ms below. At 30 they would not. */
#define CHARGE_DELAY 15
static const struct { uint16_t reg; uint8_t value; } config[] = {
    { 0x1600, 20 },   /* ms between measurements */
    { 0x1602, 100 },  /* the same while asleep */
    { 0x1604, 200 },  /* ms without a touch before it sleeps, low byte */
    { 0x1605, 0 },
    { 0x1606, 1 },    /* the chip's own choice. Never 0: by the errata, touch then fails after sleeping */
    { 0x1607, 2 },    /* measurements that must agree */
    { 0x1609, 0 },    /* no longest touch: a resting thumb must not become normal */
    { 0x160A, 20 },   /* 4 s without drift after a touch */
    { 0x160B, 0 },    /* never drift towards a touch, for the same reason */
    { 0x160C, 5 },    /* but away from it, one count a second */
    { 0x160D, 1 },    /* and start afresh once the signal is half a threshold below normal */
};
#define CONFIGS (sizeof config / sizeof config[0])

static enum { RESET, RELEASE, BOOT, CHECK, SAVING, RUNNING } step;
static i2c_master_bus_handle_t the_bus;
static i2c_master_dev_handle_t dev;
static SemaphoreHandle_t busy;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static touch_sample_t last;
static bool fresh, asleep, configured, tried, hopeless, restart_wanted;
static uint32_t waited;
static uint8_t failed, bad, covered;

static bool put(uint16_t reg, const uint8_t *data, size_t n)
{
    uint8_t b[2 + 16] = { (uint8_t)(reg >> 8), (uint8_t)reg };
    if (n > 16) return false;
    for (size_t i = 0; i < n; i++) b[2 + i] = data[i];
    return i2c_master_transmit(dev, b, 2 + n, I2C_MS) == ESP_OK;
}
static bool put16(uint16_t reg, uint16_t v)
{
    const uint8_t b[2] = { (uint8_t)v, (uint8_t)(v >> 8) };
    return put(reg, b, 2);
}
static bool get(uint16_t reg, uint8_t *data, size_t n)
{
    const uint8_t a[2] = { (uint8_t)(reg >> 8), (uint8_t)reg };
    return i2c_master_transmit_receive(dev, a, 2, data, n, I2C_MS) == ESP_OK;
}

static bool answers(void)
{
    uint8_t id;
    return get(DEVID, &id, 1) && id == IS_MTCH2120;
}

static void sensor_controls(uint8_t control[16])
{
    for (int i = 0; i < 16; i++) control[i] = 0;
    for (int i = 0; i < PADS; i++) control[channel[i]] = PAD_ON;
    control[LUMP] = PAD_ON | LOW_POWER;
}
static void charge_delays(uint8_t delay[16])
{
    for (int i = 0; i < 16; i++) delay[i] = 0;
    for (int i = 0; i < PADS; i++) delay[channel[i]] = CHARGE_DELAY;
    delay[LUMP] = CHARGE_DELAY;
}
static uint16_t lump_mask(void)
{
    uint16_t mask = 0;
    for (int i = 0; i < PADS; i++) mask |= (uint16_t)(1u << channel[i]);
    return mask;
}

static bool write_config(void)
{
    uint8_t control[16];
    sensor_controls(control);
    if (!put(SENCTRL, control, 16) || !put16(LUMPCONF0, lump_mask())) return false;
    /* The datasheet says both that 1 in DIR is an output (3.10) and that it is an input (4.2.24). With OUT at 0,
     * a wrong guess only leaves these pins as open as they were. MEASURE. */
    if (!put16(GPIO_OUT, 0) || !put16(GPIO_DIR, UNUSED) || !put16(GPIO_PIN, UNUSED)) return false;
    uint8_t delay[16];
    charge_delays(delay);
    if (!put(CSD, delay, 16)) return false;
    for (int i = 0; i < PADS; i++) {
        uint8_t t = TOUCH_THRESHOLD(i);
        if (!put(THRESHOLD + channel[i], &t, 1)) return false;
    }
    for (unsigned i = 0; i < CONFIGS; i++) if (!put(config[i].reg, &config[i].value, 1)) return false;
    return true;
}

/* Without the thresholds, which the chip adapts to the noise by itself. */
static bool holds16(uint16_t reg, uint16_t v)
{
    uint8_t got[2];
    return get(reg, got, 2) && (got[0] | got[1] << 8) == v;
}
static bool config_matches(void)
{
    uint8_t want[16], got[16];
    sensor_controls(want);
    if (!get(SENCTRL, got, 16)) return false;
    for (int i = 0; i < 16; i++) if ((got[i] ^ want[i]) & (PAD_ON | LOW_POWER)) return false;
    charge_delays(want);
    if (!get(CSD, got, 16)) return false;
    for (int i = 0; i < 16; i++) if (got[i] != want[i]) return false;
    if (!holds16(LUMPCONF0, lump_mask())) return false;
    if (!holds16(GPIO_OUT, 0) || !holds16(GPIO_DIR, UNUSED) || !holds16(GPIO_PIN, UNUSED)) return false;
    for (unsigned i = 0; i < CONFIGS; i++)
        if (!get(config[i].reg, got, 1) || got[0] != config[i].value) return false;
    return true;
}

/* One small piece of work. Every way out of a failure is a reset by the pin. */
static void work(void)
{
    uint8_t d[2];
    waited += PERIOD_MS;
    switch (step) {
    case RESET:
        i2c_master_bus_reset(the_bus); /* in case something holds it */
        gpio_set_level(PIN_TOUCH_RESET_N, 0);
        step = RELEASE;
        return;
    case RELEASE:
        gpio_set_level(PIN_TOUCH_RESET_N, 1);
        step = BOOT;
        waited = 0;
        return;
    case BOOT:
        if (answers()) step = CHECK;
        else if (waited > START_MS) { hopeless = true; step = RESET; }
        return;
    case CHECK: {
        touch_store_t known;
        store_load_touch(&known);
        /* The version stands for the thresholds, which can't be compared. */
        bool right = config_matches();
        if (right && configured && known.version != VERSION) {
            known.version = VERSION;
            store_save_touch(&known);
        }
        if (right && known.version == VERSION) {
            step = put16(DEVCTRL, DEV_AWAKE) ? RUNNING : RESET;
            failed = bad = 0;
        } else if (!tried) { /* new chip or new settings. Once only: its memory wears out */
            tried = write_config() && put16(DEVCTRL, DEV_AWAKE | DEV_SAVE);
            step = tried ? SAVING : RESET;
            waited = 0;
        } else {
            ESP_LOGW("touch", "the touch chip doesn't keep its settings");
            hopeless = true;
            step = RESET;
        }
        return;
    }
    case SAVING:
        if (waited < SAVE_MS) return;
        configured = get(DEVSTA, d, 2) && !(d[1] & SAVE_FAILED);
        step = RESET; /* it takes up part of its settings only then */
        return;
    case RUNNING: {
        uint8_t state[CHANNELS], sig[2 * CHANNELS], ref[2 * CHANNELS];
        touch_sample_t s = { 0 };
        bool wrong = false;
        if (!get(SENSTATE, state, sizeof state) || !get(SIGNAL, sig, sizeof sig) || !get(REFERENCE, ref, sizeof ref)) {
            if (++failed >= FAILURES) step = RESET;
            return;
        }
        failed = 0;
        for (int i = 0; i < PADS; i++) {
            int c = channel[i];
            s.signal[i] = (uint16_t)(sig[2 * c] | sig[2 * c + 1] << 8);
            s.reference[i] = (uint16_t)(ref[2 * c] | ref[2 * c + 1] << 8);
            if (state[c] & IN_DETECT) s.touched |= (uint8_t)(1u << i);
            else if (state[c] == 1 || state[c] == 2 || state[c] == 7) s.busy = true;
            else if (state[c] != 3 && state[c] != 4) wrong = true; /* switched off, or it can't adjust itself */
        }
        if (wrong) { /* not passed on, so the motor stops */
            if (++bad >= BAD_PADS) step = RESET;
            return;
        }
        bad = 0;
        hopeless = false;
        portENTER_CRITICAL(&lock);
        last = s;
        fresh = true;
        portEXIT_CRITICAL(&lock);
        return;
    }
    }
}

static void poll(void *arg)
{
    (void)arg;
    TickType_t at = xTaskGetTickCount();
    for (;;) {
        xSemaphoreTake(busy, portMAX_DELAY);
        if (!asleep) {
            if (restart_wanted && step == RUNNING) step = RESET;
            restart_wanted = false;
            work();
        }
        xSemaphoreGive(busy);
        if (!xTaskDelayUntil(&at, pdMS_TO_TICKS(PERIOD_MS))) at = xTaskGetTickCount();
    }
}

void touchpad_init(i2c_master_bus_handle_t bus, bool from_deep_sleep)
{
    the_bus = bus;
    i2c_device_config_t d = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDRESS, .scl_speed_hz = 400000,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &d, &dev));
    gpio_set_level(PIN_TOUCH_RESET_N, 1);
    gpio_config_t out = { .pin_bit_mask = BIT64(PIN_TOUCH_RESET_N), .mode = GPIO_MODE_OUTPUT };
    ESP_ERROR_CHECK(gpio_config(&out));
    gpio_config_t in = { .pin_bit_mask = BIT64(PIN_TOUCH_N), .mode = GPIO_MODE_INPUT };
    ESP_ERROR_CHECK(gpio_config(&in));
    ESP_ERROR_CHECK(gpio_sleep_sel_dis(PIN_TOUCH_RESET_N));
    ESP_ERROR_CHECK(gpio_sleep_sel_dis(PIN_TOUCH_N));
    /* A reset now would take the finger that woke us for normal. */
    step = from_deep_sleep ? BOOT : RESET;
    busy = xSemaphoreCreateMutex();
    assert(busy);
    BaseType_t made = xTaskCreate(poll, "touch", 4096, NULL, 6, NULL);
    assert(made == pdPASS);
}

bool touchpad_read(touch_sample_t *s)
{
    portENTER_CRITICAL(&lock);
    bool is_new = fresh;
    fresh = false;
    *s = last;
    portEXIT_CRITICAL(&lock);
    return is_new;
}

void touchpad_restart(void) { restart_wanted = true; }
bool touchpad_settled(void) { return step == RUNNING || hopeless; }

/* Asleep. The task is stopped, so these may use the chip directly. */

static bool touched_now(bool *touched) /* reading it also ends the wake-up signal */
{
    uint8_t state[LUMP + 1];
    for (int i = 0; i < 3; i++) {
        if (!get(SENSTATE, state, sizeof state)) continue;
        *touched = state[LUMP] & IN_DETECT;
        for (int p = 0; p < PADS; p++) if (state[channel[p]] & IN_DETECT) *touched = true;
        return true;
    }
    return false;
}

static void revive(void)
{
    bool t;
    i2c_master_bus_reset(the_bus);
    gpio_set_level(PIN_TOUCH_RESET_N, 0);
    vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
    gpio_set_level(PIN_TOUCH_RESET_N, 1);
    for (int ms = 0; ms < START_MS && gpio_get_level(PIN_TOUCH_N); ms += 10) vTaskDelay(pdMS_TO_TICKS(10));
    hopeless = !answers() || !put16(DEVCTRL, DEV_ASLEEP) || !touched_now(&t);
    step = hopeless ? RESET : BOOT; /* where the task goes on */
}

void touchpad_sleep(void)
{
    xSemaphoreTake(busy, portMAX_DELAY);
    asleep = true;
    covered = 0;
    bool t;
    if (step != RUNNING || !put16(DEVCTRL, DEV_ASLEEP) || !touched_now(&t)) revive();
}

bool touchpad_wanted(void)
{
    bool touched = false;
    if (!hopeless && !gpio_get_level(PIN_TOUCH_N) && !touched_now(&touched)) revive();
    /* If it doesn't let go of the line, that must not keep the chip awake. */
    if (gpio_get_level(PIN_TOUCH_N)) ESP_ERROR_CHECK(gpio_wakeup_enable(PIN_TOUCH_N, GPIO_INTR_LOW_LEVEL));
    else ESP_ERROR_CHECK(gpio_wakeup_disable(PIN_TOUCH_N));
    return touched;
}

void touchpad_check(void)
{
    bool t = false;
    if (hopeless || !answers()) { revive(); return; }
    if (!gpio_get_level(PIN_TOUCH_N)) return; /* touchpad_wanted() comes next, and looks at it */
    if (!touched_now(&t)) { revive(); return; }
    /* Something has been lying on it for two minutes, or it is wet: take that for normal. */
    covered = t ? (uint8_t)(covered + 1) : 0;
    if (covered >= 3) { put16(DEVCTRL, DEV_ASLEEP | DEV_CAL); covered = 0; }
}

bool touchpad_armed(void) { return !hopeless && gpio_get_level(PIN_TOUCH_N); }

void touchpad_wake(void)
{
    if (step == RUNNING && !put16(DEVCTRL, DEV_AWAKE)) step = RESET;
    failed = bad = 0;
    asleep = false;
    xSemaphoreGive(busy);
}
