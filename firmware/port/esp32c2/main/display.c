#include "display.h"
#include "board.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include <string.h>

#define ADDRESS  0x3C
#define I2C_MS   10
#define CHUNK    64      /* 1.6 ms on the bus, so the strain gauge never waits long */
#define CHUNKS   (SCREEN_BYTES / CHUNK)
#define PANEL_W  SCREEN_H /* the panel lies on its side, see screen.h */
#define RETRY_MS 1000
#define REFRESH_MS 1900   /* display_show() asks at least every 2 s */
#define START_TRIES 10
#define COMMAND  0x00
#define DATA     0x40

/* Waveshare's 0.91 inch module. Its panel matches Univision's UG-2832HSWEG02, whose datasheet gives these. In order: 7.5 V from the charge pump, rows in sequence, brightness (MEASURE),
 * precharge, and the level of rows that are off. */
#define ROWS_DOWN 0xC8
#define ROWS_UP   0xC0
#define DRIVER    0x8D, 0x14, 0xDA, 0x02, 0x81, 0x8F, 0xD9, 0xF1, 0xDB, 0x40
static const uint8_t setup[] = {
    COMMAND, 0xD5, 0x80, 0xA8, SCREEN_W - 1, 0xD3, 0x00, 0x40, 0x20, 0x00, 0xA4, 0xA6,
    SCREEN_TURNED ? 0xA0 : 0xA1, SCREEN_TURNED ? ROWS_UP : ROWS_DOWN, DRIVER,
};
static const uint8_t turn_on[] = { COMMAND, 0xAF };
/* Also stops the charge pump, which would drain the cell. */
static const uint8_t turn_off[] = { COMMAND, 0xAE, 0x8D, 0x10 };

static i2c_master_bus_handle_t the_bus;
static i2c_master_dev_handle_t dev;
static TaskHandle_t task;
static SemaphoreHandle_t went_off;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static view_t wanted, last; /* `last` belongs to the caller's task */

static bool send(const uint8_t *b, size_t n) { return i2c_master_transmit(dev, b, n, I2C_MS) == ESP_OK; }

static bool send_chunk(const screen_t *s, int i)
{
    uint8_t col = (uint8_t)(i * CHUNK % PANEL_W), page = (uint8_t)(i * CHUNK / PANEL_W);
    const uint8_t where[] = { COMMAND, 0x21, col, (uint8_t)(col + CHUNK - 1), 0x22, page, page };
    uint8_t b[CHUNK + 1] = { DATA };
    memcpy(b + 1, s->dots + i * CHUNK, CHUNK);
    return send(where, sizeof where) && send(b, sizeof b);
}

/* The module has no reset line. It resets itself when its supply comes up, and needs about 40 ms for
 * that. After a restart of the chip alone, it may still be on, so it is switched off first. */
static bool start(void)
{
    for (int i = 0; i < START_TRIES; i++) {
        if (send(turn_off, sizeof turn_off)) return true;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    i2c_master_bus_reset(the_bus); /* in case something holds it */
    return false;
}

static void go_dark(void)
{
    for (int i = 0; i < 3; i++)
        if (send(turn_off, sizeof turn_off)) return;
}

/* All of it, or only what has changed. */
static bool update(const screen_t *next, const screen_t *shown, bool all)
{
    if (all && !send(setup, sizeof setup)) return false;
    for (int i = 0; i < CHUNKS; i++) {
        size_t at = (size_t)i * CHUNK;
        if ((all || memcmp(next->dots + at, shown->dots + at, CHUNK) != 0) && !send_chunk(next, i)) return false;
    }
    return !all || send(turn_on, sizeof turn_on);
}

static void draw(void *arg)
{
    (void)arg;
    static screen_t next, shown;
    bool running = false, failed = false;
    TickType_t sent_all = 0, failed_at = 0;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        view_t v;
        portENTER_CRITICAL(&lock);
        v = wanted;
        portEXIT_CRITICAL(&lock);

        if (!v.on) {
            go_dark(); /* even if it seemed to have failed: it could still be lit */
            running = failed = false;
            xSemaphoreGive(went_off);
            continue;
        }
        TickType_t now = xTaskGetTickCount();
        if (failed && now - failed_at < pdMS_TO_TICKS(RETRY_MS)) continue;
        ui_draw(&v, &next);
        /* A short dip of the supply can reset the module without the chip noticing: it still answers,
         * but is dark. So everything is sent again once in a while, which can't be seen. */
        bool all = !running || now - sent_all >= pdMS_TO_TICKS(REFRESH_MS);
        running = (running || start()) && update(&next, &shown, all);
        failed = !running;
        shown = next;
        if (all) sent_all = now;
        if (failed) failed_at = now;
    }
}

void display_init(i2c_master_bus_handle_t bus)
{
    i2c_device_config_t d = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDRESS, .scl_speed_hz = 400000,
    };
    the_bus = bus;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &d, &dev));
    went_off = xSemaphoreCreateBinary();
    assert(went_off);
    BaseType_t made = xTaskCreate(draw, "display", 3072, NULL, 3, &task);
    assert(made == pdPASS);
}

void display_show(const view_t *v)
{
    static uint8_t since;
    bool same = v->on == last.on && v->bars == last.bars && v->progress == last.progress && v->menu == last.menu
             && v->item == last.item && v->items == last.items
             && !strcmp(v->title, last.title) && !strcmp(v->main, last.main);
    /* At most 20 times a second. Repeating once in a while brings a failed display back. */
    static uint16_t repeat;
    if (since < 50) { since++; return; }
    if (same && ++repeat < 2000) return;
    since = 0;
    repeat = 0;
    last = *v;
    portENTER_CRITICAL(&lock);
    wanted = *v;
    portEXIT_CRITICAL(&lock);
    xTaskNotifyGive(task);
}

void display_sleep(void)
{
    last = (view_t){ 0 };
    xSemaphoreTake(went_off, 0);
    portENTER_CRITICAL(&lock);
    wanted = (view_t){ 0 };
    portEXIT_CRITICAL(&lock);
    xTaskNotifyGive(task);
    xSemaphoreTake(went_off, pdMS_TO_TICKS(300)); /* longer than start() can take */
}
