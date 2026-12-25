#include "keys.h"
#include "board.h"
#include "esp_check.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define RELEASE_MS 200

static buttons_t keys;

static bool down(gpio_num_t pin) { return !gpio_get_level(pin); }

/* Resistors on the board hold both pins high. */
void keys_init(bool from_deep_sleep, bool *press)
{
    *press = from_deep_sleep && (esp_sleep_get_gpio_wakeup_status() & BIT64(PIN_OK));
    buttons_init(&keys, !from_deep_sleep && down(PIN_OK));
}

direction_t keys_read(uint16_t dirs_mv, buttons_t *now)
{
    direction_t d = buttons_update(&keys, down(PIN_OK), dirs_mv);
    *now = keys;
    return d;
}

void keys_ok_done(void) { buttons_ok_done(&keys); }

void keys_sleep(void)
{
    /* Awake it is an analog pin, which has its digital input switched off. */
    ESP_ERROR_CHECK(gpio_set_direction(PIN_DIRS, GPIO_MODE_INPUT));
    /* Nobody was pressing a moment ago. So if it is low, something leaks or is stuck. */
    keys.dirs_stuck |= down(PIN_DIRS);
}

/* A stuck button must not keep the chip awake, so wait for its release instead. */
static void wake_on_change(gpio_num_t pin, bool is_down)
{
    ESP_ERROR_CHECK(gpio_wakeup_enable(pin, is_down ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL));
}

bool keys_wanted(bool *press)
{
    bool ok = down(PIN_OK), dirs = down(PIN_DIRS);
    if ((keys.ok_stuck && !ok) || (keys.dirs_stuck && !dirs)) {
        for (int ms = 0; ms < RELEASE_MS; ms += 10) { /* it has to stay released */
            vTaskDelay(pdMS_TO_TICKS(10));
            ok |= down(PIN_OK);
            dirs |= down(PIN_DIRS);
        }
        keys.ok_stuck &= ok;
        keys.dirs_stuck &= dirs;
    }
    *press = ok && !keys.ok_stuck;
    if (*press || (dirs && !keys.dirs_stuck)) return true;
    wake_on_change(PIN_OK, ok);
    wake_on_change(PIN_DIRS, dirs);
    return false;
}

bool keys_all_released(void) { return !keys.ok_stuck && !keys.dirs_stuck; }

void keys_wake(void) { ESP_ERROR_CHECK(gpio_set_direction(PIN_DIRS, GPIO_MODE_DISABLE)); }
