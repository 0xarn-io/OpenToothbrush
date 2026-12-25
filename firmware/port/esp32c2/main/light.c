/* The chip has no RMT block, so SPI2 makes the signal: 4 SPI bits for each bit of the LED, 1000
 * for a 0 and 1100 for a 1. At 40 MHz / 13 one SPI bit takes 325 ns, so a high part lasts 325 or
 * 650 ns and the whole bit 1.3 us. The datasheet asks for 220 to 380, at least 580, and at least 1.25 us. */
#include "light.h"
#ifdef BENCH_LOG /* keep the pin for serial output */
void light_init(void) {}
void light_show(light_t l) { (void)l; }
void light_sleep(void) {}
void light_wake(void) {}
#else
#include "board.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_attr.h"
#include "esp_rom_gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "soc/gpio_sig_map.h"
#include <string.h>

#define CLOCK_HZ  3080000
#define LATCH     120          /* bytes of zeros, 312 us: at least 280 ends the message */
#define REPEAT_MS 200u         /* a disturbed message is soon corrected */

static spi_device_handle_t dev;
static DMA_ATTR uint8_t bytes[1 + 12 * LIGHTS + LATCH];
static spi_transaction_t message;
static bool sending;
static light_t shown;
static uint32_t since;

static uint8_t *put(uint8_t *p, uint8_t v)
{
    for (int i = 0; i < 4; i++, v = (uint8_t)(v << 2))
        *p++ = (uint8_t)((v & 0x80 ? 0xC0 : 0x80) | (v & 0x40 ? 0x0C : 0x08));
    return p;
}

static bool finish(TickType_t wait)
{
    spi_transaction_t *done;
    if (sending && spi_device_get_trans_result(dev, &done, wait) == ESP_OK) sending = false;
    return !sending;
}

static void send(light_t l)
{
    uint8_t *p = bytes + 1;
    for (int i = 0; i < LIGHTS; i++) p = put(put(put(p, l.g), l.r), l.b);
    message = (spi_transaction_t){ .length = sizeof bytes * 8, .tx_buffer = bytes };
    sending = spi_device_queue_trans(dev, &message, 0) == ESP_OK;
    shown = l;
    since = 0;
}

void light_init(void)
{
    spi_bus_config_t b = { .mosi_io_num = PIN_LIGHT, .miso_io_num = -1, .sclk_io_num = -1,
                           .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = sizeof bytes };
    spi_device_interface_config_t d = { .clock_speed_hz = CLOCK_HZ, .spics_io_num = -1, .queue_size = 1 };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &b, SPI_DMA_CH_AUTO));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &d, &dev));
    ESP_ERROR_CHECK(gpio_sleep_sel_dis(PIN_LIGHT));
    /* The chip's start-up text may have lit it. */
    send((light_t){ 0 });
}

void light_show(light_t l)
{
    since++;
    bool same = memcmp(&l, &shown, sizeof l) == 0;
    if ((!same || since >= REPEAT_MS) && finish(0)) send(l);
}

void light_sleep(void)
{
    finish(pdMS_TO_TICKS(10));
    if (!sending) send((light_t){ 0 });
    finish(pdMS_TO_TICKS(10));
    gpio_set_level(PIN_LIGHT, 0);
    gpio_set_direction(PIN_LIGHT, GPIO_MODE_OUTPUT);
    esp_rom_gpio_connect_out_signal(PIN_LIGHT, SIG_GPIO_OUT_IDX, false, false);
}

void light_wake(void)
{
    esp_rom_gpio_connect_out_signal(PIN_LIGHT, FSPID_OUT_IDX, false, false);
}
#endif
