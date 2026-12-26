#include "temperature.h"
#include "driver/temperature_sensor.h"
#include "readings.h"
#include "sense.h"

#define EVERY_MS 50u
#define FAILURES 5u

static temperature_sensor_handle_t sensor;
static bool on;
static uint32_t since = EVERY_MS;
static uint8_t failed;
static int16_t last = TEMP_INVALID;

void temperature_wake(void)
{
    on = sensor && temperature_sensor_enable(sensor) == ESP_OK;
    since = EVERY_MS;
    failed = 0;
    last = TEMP_INVALID;
}

/* If it doesn't work, the motor doesn't start and the brush doesn't charge. */
void temperature_init(void)
{
    temperature_sensor_config_t c = TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);
    if (temperature_sensor_install(&c, &sensor) != ESP_OK) sensor = NULL;
    temperature_wake();
}

int16_t temperature_read(void)
{
    if (!on) return TEMP_INVALID;
    if (++since < EVERY_MS) return last;
    since = 0;
    float c;
    int16_t t = temperature_sensor_get_celsius(sensor, &c) == ESP_OK ? chip_temp_c(c) : TEMP_INVALID;
    if (t != TEMP_INVALID) { last = t; failed = 0; }
    else if (failed < FAILURES && ++failed == FAILURES) last = TEMP_INVALID;
    return last;
}

void temperature_sleep(void)
{
    if (on) temperature_sensor_disable(sensor);
    on = false;
}
