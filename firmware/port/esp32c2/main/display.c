#include "display.h"
#include "board.h"
#include "esp_check.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include <string.h>

#define ADDRESS  0x3C
#define I2C_MS   10
#define CHUNK    64      /* 1.6 ms on the bus, so the joystick never waits long */
#define CHUNKS   (SCREEN_BYTES / CHUNK)
#define PANEL_W  SCREEN_H /* the panel lies on its side, see screen.h */
#define RETRY_MS 1000
#define COMMAND  0x00
#define DATA     0x40

#ifdef SCREEN_SSD1306
/* Bench module, 0.91 inch. From the datasheet of its panel, UG-2832HSWEG02. */
#define ROWS_DOWN 0xC8
#define ROWS_UP   0xC0
#define DRIVER    0x8D, 0x14, 0xDA, 0x02, 0x81, 0x8F, 0xD9, 0xF1, 0xDB, 0x40
#else
/* The brush's panel, ER-OLED0.87-1, SSD1316. Its datasheet has no start-up commands. These follow
 * the SSD1316's datasheet and u8g2's setup for a similar panel. In order: 7.5 V from the charge
 * pump (this panel allows no more), current set by the resistor on the board, segments wired
 * from both sides, brightness (MEASURE), precharge, and the level of rows that are off. */
#define ROWS_DOWN 0xC0
#define ROWS_UP   0xC8
#define DRIVER    0x8D, 0x15, 0xAD, 0x02, 0xDA, 0x12, 0x81, 0x7F, 0xD9, 0x22, 0xDB, 0x20
#endif
static const uint8_t setup[] = {
    COMMAND, 0xAE, 0xD5, 0x80, 0xA8, SCREEN_W - 1, 0xD3, 0x00, 0x40, 0x20, 0x00, 0xA4, 0xA6,
    SCREEN_TURNED ? 0xA0 : 0xA1, SCREEN_TURNED ? ROWS_UP : ROWS_DOWN, DRIVER,
};
static const uint8_t turn_on[] = { COMMAND, 0xAF };
/* Also stops the charge pump, which is fed straight from the cell. So does a reset. */
static const uint8_t turn_off[] = { COMMAND, 0xAE, 0x8D, 0x10 };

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

static void reset_low(void) { gpio_set_level(PIN_SCREEN_RST, 0); }

static bool start(void)
{
    reset_low();
    esp_rom_delay_us(20);
    gpio_set_level(PIN_SCREEN_RST, 1);
    esp_rom_delay_us(20);
    return send(setup, sizeof setup);
}

static void draw(void *arg)
{
    (void)arg;
    static screen_t next, shown;
    bool running = false;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        view_t v;
        portENTER_CRITICAL(&lock);
        v = wanted;
        portEXIT_CRITICAL(&lock);

        if (!v.on) {
            if (running && !send(turn_off, sizeof turn_off)) reset_low(); /* also dark */
            running = false;
            xSemaphoreGive(went_off);
            continue;
        }
        ui_draw(&v, &next);
        bool fresh = !running, ok = running || start();
        for (int i = 0; i < CHUNKS && ok; i++) {
            size_t at = (size_t)i * CHUNK;
            if (fresh || memcmp(next.dots + at, shown.dots + at, CHUNK) != 0) ok = send_chunk(&next, i);
        }
        if (ok && fresh) ok = send(turn_on, sizeof turn_on);
        shown = next;
        running = ok;
        if (!ok) {
            /* In reset it can't hold the bus that the joystick needs. */
            reset_low();
            vTaskDelay(pdMS_TO_TICKS(RETRY_MS));
        }
    }
}

void display_init(i2c_master_bus_handle_t bus)
{
    i2c_device_config_t d = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDRESS, .scl_speed_hz = 400000,
    };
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
    if (!xSemaphoreTake(went_off, pdMS_TO_TICKS(100))) reset_low();
}
