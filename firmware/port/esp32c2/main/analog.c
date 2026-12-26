#include "analog.h"
#include "board.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"
#include "esp_timer.h"

#define CH_CURRENT ADC_CHANNEL_0
#define CH_ID      ADC_CHANNEL_2
#define CH_CELL    ADC_CHANNEL_3
#define SAMPLES    4   /* of the current, each ms */
#define SETTLE_MS  10  /* the ID pin has 10k and 100 nF, powered when awake */
#define RAW_FULL   4095

static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t cal_low, cal_high;
static int low_full_mv;  /* voltage at full scale in the low range */
static uint32_t count;
#define APART_US 250
#define LATE_US  10
#define EARLY_US 25 /* the main loop may start this much later than usual */
_Static_assert(sizeof ((readings_t *)0)->fast_uv == SAMPLES * sizeof(uint32_t), "one for each sample");

void analog_init(void)
{
    adc_oneshot_unit_init_cfg_t u = { .unit_id = ADC_UNIT_1 };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&u, &adc));
    adc_oneshot_chan_cfg_t c = { .atten = ADC_ATTEN_DB_0, .bitwidth = ADC_BITWIDTH_12 };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, CH_CURRENT, &c));
    c.atten = ADC_ATTEN_DB_12;
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, CH_CELL, &c));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, CH_ID, &c));

    /* A chip without factory calibration never becomes ready: the core reports a sensor
     * fault instead of trusting a guessed voltage. */
    adc_cali_line_fitting_config_t k = { .unit_id = ADC_UNIT_1, .bitwidth = ADC_BITWIDTH_12 };
    k.atten = ADC_ATTEN_DB_0;
    if (adc_cali_create_scheme_line_fitting(&k, &cal_low) != ESP_OK
        || adc_cali_raw_to_voltage(cal_low, RAW_FULL, &low_full_mv) != ESP_OK) low_full_mv = 0;
    k.atten = ADC_ATTEN_DB_12;
    if (adc_cali_create_scheme_line_fitting(&k, &cal_high) != ESP_OK) cal_high = NULL;
}

void analog_restart(void) { count = 0; }

bool analog_ready(void) { return count >= SETTLE_MS && cal_high && low_full_mv > 0; }

bool analog_read(readings_t *r, bool spread)
{
    /* The PWM and this timer run from the same crystal, and 250 us are 5 PWM cycles. So samples on a
     * fixed grid all see the same part of the PWM cycle, and its ripple doesn't disturb them. */
    static int64_t grid;
    int64_t start = esp_timer_get_time();
    grid += 1000;
    r->even = spread && start <= grid && grid - start < 2 * EARLY_US;
    if (!r->even) grid = start + EARLY_US;
    if (!cal_high || low_full_mv <= 0) return false;
    int raw, sum = 0, mv;
    for (int i = 0; i < SAMPLES; i++) {
        if (spread) {
            int64_t due = grid + i * APART_US, now;
            while ((now = esp_timer_get_time()) < due) {}
            if (now > due + LATE_US) r->even = false;
        }
        if (adc_oneshot_read(adc, CH_CURRENT, &raw) != ESP_OK) { r->even = false; return false; }
        r->fast_uv[i] = (uint32_t)((uint64_t)raw * (uint32_t)low_full_mv * 1000u / RAW_FULL);
        sum += raw;
    }
    r->shunt_uv = (uint32_t)((uint64_t)sum * (uint32_t)low_full_mv * 1000u / (RAW_FULL * SAMPLES));

    bool cell = count & 1u;
    if (adc_oneshot_get_calibrated_result(adc, cal_high, cell ? CH_CELL : CH_ID, &mv) != ESP_OK || mv < 0)
        return false;
    if (cell) r->cell_mv = (uint16_t)(2 * mv);
    else r->id_mv = (uint16_t)mv;
    count++;
    return true;
}

uint16_t analog_cell_mv(void)
{
    int mv, sum = 0;
    if (!cal_high) return 0;
    for (int i = 0; i < 16; i++) {
        if (adc_oneshot_get_calibrated_result(adc, cal_high, CH_CELL, &mv) != ESP_OK || mv < 0) return 0;
        sum += mv;
    }
    return (uint16_t)(sum / 8); /* the pin sees half the voltage */
}
