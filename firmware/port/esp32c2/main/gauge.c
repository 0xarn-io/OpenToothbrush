#include "gauge.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#define ADDRESS    0x2A
#define I2C_MS     5
#define PERIOD_MS  10
#define ABSENT_MS  1000 /* look again this often */
#define WARM_UP_MS 600  /* its regulator and the bridge */
#define DEAD_MS    300  /* nothing new in this time */

/* Registers, from the NAU7802 datasheet, revision 2.6 */
#define PU_CTRL  0x00
#define RESET    0x01u
#define DIGITAL  0x02u
#define ANALOG   0x04u
#define POWERED  0x08u
#define START    0x10u
#define READY    0x20u
#define OWN_AVDD 0x80u
#define CTRL1    0x01
/* The bridge gets 3.0 V: the regulator needs 0.3 V more than it gives, and at this gain the inputs
 * must be 1.5 V away from both ends, so on a 3.3 V supply no other value fits. MEASURE. */
#define AVDD_3V0_GAIN_128 (5u << 3 | 7u)
#define CTRL2    0x02
#define RATE_40  (2u << 4)
#define CALIBRATE 0x04u
#define CAL_ERR  0x08u
#define RESULT   0x12
#define ADC_REG  0x15
#define PGA_REG  0x1B
#define POWER    0x1C
#define USE_CAP  0x80u  /* the 330 pF between VIN2P and VIN2N */
#define REVISION 0x1F

static enum { FIND, SET_UP, WARM_UP, CALIBRATING, RUNNING } step;
static i2c_master_bus_handle_t the_bus;
static i2c_master_dev_handle_t dev;
static SemaphoreHandle_t busy;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static gauge_t last;
static bool asleep;
static uint32_t waited;

static bool put(uint8_t reg, uint8_t v)
{
    const uint8_t b[2] = { reg, v };
    return i2c_master_transmit(dev, b, 2, I2C_MS) == ESP_OK;
}
static bool get(uint8_t reg, uint8_t *data, size_t n)
{
    return i2c_master_transmit_receive(dev, &reg, 1, data, n, I2C_MS) == ESP_OK;
}

static void lost(void)
{
    portENTER_CRITICAL(&lock);
    last = (gauge_t){ 0 };
    portEXIT_CRITICAL(&lock);
    step = FIND;
}

/* One small piece of work. False: something is wrong, start again. */
static bool work(void)
{
    uint8_t v, d[3];
    waited += PERIOD_MS;
    switch (step) {
    case FIND:
        if (i2c_master_probe(the_bus, ADDRESS, I2C_MS) != ESP_OK) return false;
        if (!put(PU_CTRL, RESET) || !put(PU_CTRL, DIGITAL)) return false;
        step = SET_UP;
        return true;
    case SET_UP:
        if (!get(REVISION, &v, 1) || (v & 0x0F) != 0x0F || !get(PU_CTRL, &v, 1) || !(v & POWERED)) return false;
        step = WARM_UP;
        waited = 0;
        return put(CTRL1, AVDD_3V0_GAIN_128) && put(CTRL2, RATE_40) && put(ADC_REG, 0x30) && put(PGA_REG, 0)
            && put(POWER, USE_CAP) && put(PU_CTRL, OWN_AVDD | ANALOG | DIGITAL);
    case WARM_UP:
        if (waited < WARM_UP_MS) return true;
        step = CALIBRATING; /* its own offset, not the brush */
        waited = 0;
        return put(CTRL2, RATE_40 | CALIBRATE);
    case CALIBRATING:
        if (!get(CTRL2, &v, 1) || waited > 1000) return false;
        if (v & CALIBRATE) return true;
        if (v & CAL_ERR) return false;
        step = RUNNING;
        waited = 0;
        return put(PU_CTRL, OWN_AVDD | START | ANALOG | DIGITAL);
    case RUNNING:
        if (!get(PU_CTRL, &v, 1) || !(v & ANALOG) || waited > DEAD_MS) return false; /* or it has restarted */
        if (!(v & READY)) return true;
        if (!get(RESULT, d, 3)) return false;
        waited = 0;
        int32_t counts = (int32_t)((uint32_t)d[0] << 24 | (uint32_t)d[1] << 16 | (uint32_t)d[2] << 8) >> 8;
        /* At the end of the range a wire is broken. */
        bool fine = counts > -0x7FFF00 && counts < 0x7FFF00;
        portENTER_CRITICAL(&lock);
        last = (gauge_t){ .ok = fine, .fresh = fine, .counts = counts };
        portEXIT_CRITICAL(&lock);
        return true;
    }
    return false;
}

static void poll(void *arg)
{
    (void)arg;
    for (;;) {
        bool fine = true;
        xSemaphoreTake(busy, portMAX_DELAY);
        if (!asleep) {
            fine = work();
            if (!fine) lost();
        }
        xSemaphoreGive(busy);
        vTaskDelay(pdMS_TO_TICKS(fine ? PERIOD_MS : ABSENT_MS));
    }
}

void gauge_init(i2c_master_bus_handle_t bus)
{
    the_bus = bus;
    i2c_device_config_t d = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDRESS, .scl_speed_hz = 400000,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &d, &dev));
    busy = xSemaphoreCreateMutex();
    assert(busy);
    BaseType_t made = xTaskCreate(poll, "gauge", 3072, NULL, 5, NULL);
    assert(made == pdPASS);
}

void gauge_read(gauge_t *g)
{
    portENTER_CRITICAL(&lock);
    *g = last;
    last.fresh = false;
    portEXIT_CRITICAL(&lock);
}

void gauge_sleep(void)
{
    xSemaphoreTake(busy, portMAX_DELAY);
    asleep = true;
    if (step != FIND) /* left on, it would empty the cell */
        for (int i = 0; i < 3 && !put(PU_CTRL, 0); i++) {}
    lost();
    xSemaphoreGive(busy);
}

void gauge_wake(void)
{
    xSemaphoreTake(busy, portMAX_DELAY);
    asleep = false;
    xSemaphoreGive(busy);
}
