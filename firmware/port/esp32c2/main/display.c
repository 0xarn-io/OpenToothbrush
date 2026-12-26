#include "display.h"
#include "board.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include <string.h>

#define ADDRESS  0x3C
#define I2C_MS   10
#define RETRY_MS 1000
#define REFRESH_MS 1900   /* display_show() asks at least every 2 s */
#define START_TRIES 10
#define COMMAND  0x00
#define DATA     0x40

/* MEASURE the brightness (0x81) through the case. */
#if SCREEN_CHIP == SCREEN_SH1107
/* The values that Adafruit's and u8g2's open drivers use for 64 x 128 panels: 64 of the chip's 128 rows,
 * starting at row 0x60, which other panels may have elsewhere. The supply for the dots (0xAD) isn't set,
 * because it is on after a reset, starts and stops with the display, and must not be touched while
 * that is on. */
#define ORDER SCREEN_TALL
static const uint8_t setup[] = {
    COMMAND, 0xD5, 0x51, 0xA8, SCREEN_W - 1, 0xD3, 0x60, 0xDC, 0x00, 0x20, 0xA0, 0xC0,
    0x81, 0x4F, 0xD9, 0x22, 0xDB, 0x35, 0xA4,
};
static const uint8_t turn_off[] = { COMMAND, 0xAE };
#elif SCREEN_CHIP == SCREEN_SSD1312
/* From its datasheet, with 7.5 V from the charge pump. UNCHECKED against a panel: whether 0xC0 or 0xC8 is
 * right (else it is mirrored), and whether the module sets the current itself (0xAD). */
#define ORDER SCREEN_LYING
static const uint8_t setup[] = {
    COMMAND, 0xD5, 0x80, 0xA8, SCREEN_W - 1, 0xD3, 0x00, 0x40, 0x20, 0x00, 0xA1, 0xC0,
    0x8D, 0x12, 0xDA, 0x12, 0x81, 0x8F, 0xD9, 0xF1, 0xDB, 0x40, 0xA4,
};
/* Also stops the charge pump, which would drain the cell. */
static const uint8_t turn_off[] = { COMMAND, 0xAE, 0x8D, 0x10 };
#else
#error "Unknown SCREEN_CHIP"
#endif
static const uint8_t turn_on[] = { COMMAND, 0xAF };

static i2c_master_bus_handle_t the_bus;
static i2c_master_dev_handle_t dev;
static TaskHandle_t task;
static SemaphoreHandle_t went_off;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static view_t wanted, last; /* `last` belongs to the caller's task */

static bool send(const uint8_t *b, size_t n) { return i2c_master_transmit(dev, b, n, I2C_MS) == ESP_OK; }

/* 1.6 ms on the bus, so the touch chip never waits long. */
static bool send_piece(const uint8_t *dots, int i)
{
#if SCREEN_CHIP == SCREEN_SH1107
    const uint8_t where[] = { COMMAND, (uint8_t)(0xB0 + i), 0x00, 0x10 };
#else
    uint8_t col = (uint8_t)(i % 2 * PIECE), page = (uint8_t)(i / 2);
    const uint8_t where[] = { COMMAND, 0x21, col, (uint8_t)(col + PIECE - 1), 0x22, page, page };
#endif
    uint8_t b[PIECE + 1] = { DATA };
    memcpy(b + 1, dots, PIECE);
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
static bool update(const screen_t *next, bool inverted, bool all)
{
    static uint8_t shown[PIECES][PIECE];
    const uint8_t invert[] = { COMMAND, inverted ? 0xA7 : 0xA6 };
    if ((all && !send(setup, sizeof setup)) || !send(invert, sizeof invert)) return false;
    for (int i = 0; i < PIECES; i++) {
        uint8_t dots[PIECE];
        screen_piece(dots, next, i, ORDER, SCREEN_TURNED);
        if (!all && memcmp(dots, shown[i], PIECE) == 0) continue;
        if (!send_piece(dots, i)) return false; /* then all of it is sent again */
        memcpy(shown[i], dots, PIECE);
    }
    return !all || send(turn_on, sizeof turn_on);
}

static void draw(void *arg)
{
    (void)arg;
    static screen_t next;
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
        running = (running || start()) && update(&next, v.inverted, all);
        failed = !running;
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
             && v->item == last.item && v->items == last.items && v->alarm == last.alarm
             && v->inverted == last.inverted && v->tick == last.tick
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
