#include "motor.h"
#include "board.h"
#include "bridge.h"
#include "driver/gptimer.h"
#include "driver/ledc.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "guard.h"
#include "hal/gpio_ll.h"
#include "hal/ledc_ll.h"

#define PWM_HZ   20000u
#define PWM_BITS LEDC_TIMER_11_BIT
#define PWM_TOP  2048u
#define TICK_US  1000u
#define MODE     LEDC_LOW_SPEED_MODE
#define CH1      LEDC_CHANNEL_0
#define CH2      LEDC_CHANNEL_1

/* Everything the interrupt touches is in RAM: it also runs while flash is busy. */
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static guard_t guard;
static bridge_t phase[2];
static uint32_t half_us;   /* 0: no reversing */
static volatile bool motor_on;
static bool reversed;
static uint64_t next_tick, next_flip;
static gptimer_handle_t timer;
static TaskHandle_t task;

static IRAM_ATTR void pwm_set(ledc_channel_t ch, uint32_t duty)
{
    ledc_dev_t *hw = LEDC_LL_GET_HW(0);
    ledc_ll_set_hpoint(hw, MODE, ch, 0);
    ledc_ll_set_duty_int_part(hw, MODE, ch, duty);
    ledc_ll_set_duty_start(hw, MODE, ch);
    ledc_ll_ls_channel_update(hw, MODE, ch);
}

static IRAM_ATTR void load(void)
{
    const bridge_t *b = &phase[reversed];
    pwm_set(CH1, b->in1);
    pwm_set(CH2, b->in2);
}

static IRAM_ATTR void off(void)
{
    motor_on = false;
    half_us = 0;
    pwm_set(CH1, 0);
    pwm_set(CH2, 0);
}

/* One alarm serves both the tick and the reversal: it is set for whichever is next. */
static IRAM_ATTR bool on_alarm(gptimer_handle_t t, const gptimer_alarm_event_data_t *e, void *arg)
{
    (void)arg;
    BaseType_t woken = pdFALSE;
    uint64_t now = e->count_value;

    portENTER_CRITICAL_ISR(&lock);
    if (half_us && now >= next_flip) {
        reversed = !reversed;
        load();
        next_flip += half_us;
        if (next_flip <= now) next_flip = now + half_us;
    }
    if (now >= next_tick) {
        next_tick += TICK_US;
        if (next_tick <= now) next_tick = now + TICK_US;
        if (!guard_tick(&guard, motor_on)) {
            off();
            gpio_ll_set_level(GPIO_LL_GET_HW(0), PIN_AWAKE, 0);
        }
        vTaskNotifyGiveFromISR(task, &woken);
    }
    gptimer_alarm_config_t next = {
        .alarm_count = half_us && next_flip < next_tick ? next_flip : next_tick,
    };
    gptimer_set_alarm_action(t, &next);
    portEXIT_CRITICAL_ISR(&lock);
    return woken == pdTRUE;
}

/* A crash: motor off before anything is printed. */
void __real_esp_panic_handler(void *info);
void __wrap_esp_panic_handler(void *info);
IRAM_ATTR void __wrap_esp_panic_handler(void *info)
{
    gpio_ll_set_level(GPIO_LL_GET_HW(0), PIN_AWAKE, 0);
    __real_esp_panic_handler(info);
}

void motor_pins_safe(void)
{
    gpio_config_t out = {
        .pin_bit_mask = BIT64(PIN_AWAKE) | BIT64(PIN_IN1) | BIT64(PIN_IN2),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_set_level(PIN_AWAKE, 0);
    gpio_set_level(PIN_IN1, 0);
    gpio_set_level(PIN_IN2, 0);
    ESP_ERROR_CHECK(gpio_config(&out));
}

void motor_init(TaskHandle_t ticked)
{
    task = ticked;
    ledc_timer_config_t t = {
        .speed_mode = MODE, .duty_resolution = PWM_BITS, .timer_num = LEDC_TIMER_0,
        .freq_hz = PWM_HZ, .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&t));
    ledc_channel_config_t c = { .speed_mode = MODE, .timer_sel = LEDC_TIMER_0 };
    c.gpio_num = PIN_IN1; c.channel = CH1;
    ESP_ERROR_CHECK(ledc_channel_config(&c));
    c.gpio_num = PIN_IN2; c.channel = CH2;
    ESP_ERROR_CHECK(ledc_channel_config(&c));

    gptimer_config_t g = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT, .direction = GPTIMER_COUNT_UP, .resolution_hz = 1000000,
    };
    ESP_ERROR_CHECK(gptimer_new_timer(&g, &timer));
    gptimer_event_callbacks_t cb = { .on_alarm = on_alarm };
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(timer, &cb, NULL));
    ESP_ERROR_CHECK(gptimer_enable(timer));
}

void motor_awake(void)
{
    guard = (guard_t){ 0 };
    next_tick = TICK_US;
    gptimer_alarm_config_t first = { .alarm_count = TICK_US };
    ESP_ERROR_CHECK(gptimer_set_raw_count(timer, 0));
    ESP_ERROR_CHECK(gptimer_set_alarm_action(timer, &first));
    gpio_set_level(PIN_AWAKE, 1);
    ESP_ERROR_CHECK(gptimer_start(timer));
}

void motor_asleep(void)
{
    motor_write(&(drive_t){ 0 });
    gpio_set_level(PIN_AWAKE, 0);
    ESP_ERROR_CHECK(gptimer_stop(timer));
}

void motor_write(const drive_t *d)
{
    bridge_t fwd = bridge_compute(d->duty_pm, false, PWM_TOP, 0);
    bridge_t rev = bridge_compute(d->duty_pm, true, PWM_TOP, 0);
    uint64_t now = 0;
    gptimer_get_raw_count(timer, &now);

    portENTER_CRITICAL(&lock);
    if (d->mode == DRIVE_OFF || guard.tripped) {
        off();
    } else {
        phase[0] = fwd;
        phase[1] = rev;
        if (d->mode == DRIVE_AC) {
            /* The first reversal is noticed at the next tick at the latest. */
            if (!half_us) next_flip = now + d->half_period_us;
            half_us = d->half_period_us;
        } else {
            half_us = 0;
            reversed = false;
        }
        load();
        motor_on = true;
    }
    portEXIT_CRITICAL(&lock);
}

void motor_checkin(void) { guard_checkin(&guard); }
bool motor_guard_tripped(void) { return guard.tripped; }
