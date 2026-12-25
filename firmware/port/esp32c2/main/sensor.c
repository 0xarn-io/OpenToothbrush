#include "sensor.h"
#include "board.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "readings.h"
#include "sense.h"

#define ADDRESS   0x35
#define PERIOD_MS 10
#define LOST_MS   60   /* five missed readings */
#define I2C_MS    5

/* Registers */
#define CONFIG_1  0x00
#define CONFIG_2  0x01
#define X_THR     0x04
#define INT_CFG   0x08
#define T_RESULT  0x10
#define STATUS    0x18
#define AVERAGE_32   (5u << 2)
#define CONTINUOUS   2u
#define WATCHING     (1u << 5 | 3u)      /* both field directions, wake-up and sleep mode */
#define ALL_AXES_20MS (7u << 4 | 4u)
#define INT_ON_LEVEL (1u << 6 | 1u << 2) /* held low until the chip talks to the sensor */
#define POWERED_UP   (1u << 4)

static i2c_master_bus_handle_t bus;
static i2c_master_dev_handle_t dev;
static SemaphoreHandle_t busy;   /* held by whoever talks to the sensor */
static QueueHandle_t moves;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static joystick_t joy;
static sensor_t last = { .temp_c = TEMP_INVALID };
static uint32_t age_ms = LOST_MS;
static bool configured, asleep;
static uint8_t set_count, same_count;

static bool put(uint8_t reg, const uint8_t *data, size_t n)
{
    uint8_t b[8] = { reg };
    for (size_t i = 0; i < n; i++) b[i + 1] = data[i];
    return i2c_master_transmit(dev, b, n + 1, I2C_MS) == ESP_OK;
}

static bool get(uint8_t reg, uint8_t *data, size_t n)
{
    return i2c_master_transmit_receive(dev, &reg, 1, data, n, I2C_MS) == ESP_OK;
}

static bool configure(void)
{
    /* Interrupt off first, in standby. Measuring starts with the last write. */
    const uint8_t standby = 0, none = 0, clear = POWERED_UP;
    const uint8_t setup[] = { ALL_AXES_20MS, 0, 0, 0, 0, 1 }; /* 40 mT, no levels, temperature on */
    const uint8_t average = AVERAGE_32, run = CONTINUOUS;
    return put(CONFIG_2, &standby, 1) && put(INT_CFG, &none, 1) && put(CONFIG_1, &average, 1)
        && put(0x02, setup, sizeof setup) && put(STATUS, &clear, 1) && put(CONFIG_2, &run, 1);
}

static int16_t word(const uint8_t *p) { return (int16_t)(p[0] << 8 | p[1]); }

static void sample(void)
{
    uint8_t d[9];
    if (!configured) {
        configured = configure();
        same_count = 0;
        if (!configured) i2c_master_bus_reset(bus);
        return;
    }
    if (!get(T_RESULT, d, sizeof d)) { configured = false; return; }
    if (d[8] & POWERED_UP) { configured = false; return; } /* it has restarted by itself */
    /* The sensor counts its measurements. If the count stands still, the values are old. */
    same_count = d[8] >> 5 == set_count ? (uint8_t)(same_count + 1) : 0;
    set_count = d[8] >> 5;
    if (same_count >= 5) { configured = false; return; }
    if (same_count) return;

    joy_dir_t dir = joystick_update(&joy, word(d + 2), word(d + 4), word(d + 6), PERIOD_MS);
    if (dir) xQueueSend(moves, &dir, 0);
    portENTER_CRITICAL(&lock);
    last.pressed = joy.press.pressed;
    last.moved = joy.press.pressed || joy.dir;
    last.temp_c = tmag_temp_c((uint16_t)word(d));
    age_ms = 0;
    portEXIT_CRITICAL(&lock);
}

static void poll(void *arg)
{
    (void)arg;
    for (;;) {
        xSemaphoreTake(busy, portMAX_DELAY);
        if (!asleep) sample();
        xSemaphoreGive(busy);
        vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
    }
}

static bool restore(void)
{
    uint8_t level[3], d[6];
    if (!get(X_THR, level, sizeof level) || !get(T_RESULT + 2, d, sizeof d)) return false;
    joystick_restore(&joy, level, word(d), word(d + 2));
    return joystick_woke_by_press(&joy, word(d + 4));
}

i2c_master_bus_handle_t sensor_init(bool from_deep_sleep, bool *press)
{
    i2c_master_bus_config_t b = {
        .i2c_port = I2C_NUM_0, .sda_io_num = PIN_SDA, .scl_io_num = PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&b, &bus));
    i2c_device_config_t d = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDRESS, .scl_speed_hz = 400000,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &d, &dev));
    *press = from_deep_sleep && restore();
    busy = xSemaphoreCreateMutex();
    moves = xQueueCreate(4, sizeof(joy_dir_t));
    assert(busy && moves);
    BaseType_t made = xTaskCreate(poll, "sensor", 3072, NULL, 10, NULL);
    assert(made == pdPASS);
    return bus;
}

void sensor_read(sensor_t *s)
{
    portENTER_CRITICAL(&lock);
    if (age_ms < LOST_MS) age_ms++;
    *s = last;
    s->ok = age_ms < LOST_MS;
    portEXIT_CRITICAL(&lock);
    if (!s->ok) *s = (sensor_t){ .temp_c = TEMP_INVALID };
}

joy_dir_t sensor_direction(void)
{
    joy_dir_t d;
    return xQueueReceive(moves, &d, 0) ? d : JOY_NONE;
}

bool sensor_sleep(void)
{
    const uint8_t standby = 0, once = 0, watch = WATCHING, level_int = INT_ON_LEVEL;
    uint8_t level[3];
    xSemaphoreTake(busy, portMAX_DELAY);
    asleep = true;
    bool ok = joystick_wake_levels(&joy, level)
        && put(CONFIG_2, &standby, 1) && put(CONFIG_1, &once, 1)
        && put(X_THR, level, sizeof level) && put(INT_CFG, &level_int, 1)
        && put(CONFIG_2, &watch, 1);
    xSemaphoreGive(busy);
    return ok;
}

bool sensor_answers(void)
{
    uint8_t status;
    return get(STATUS, &status, 1);
}

bool sensor_wake(void)
{
    uint8_t d[2];
    xSemaphoreTake(busy, portMAX_DELAY);
    /* The measurement that raised the alarm is still there. */
    bool press = !gpio_get_level(PIN_JOY_N) && get(T_RESULT + 6, d, 2)
              && joystick_woke_by_press(&joy, word(d));
    configured = false;
    asleep = false;
    xQueueReset(moves);
    portENTER_CRITICAL(&lock);
    age_ms = LOST_MS;
    portEXIT_CRITICAL(&lock);
    xSemaphoreGive(busy);
    return press;
}
