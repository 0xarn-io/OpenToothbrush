#include "analog.h"
#include "board.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"

#define CH_CURRENT ADC_CHANNEL_0
#define CH_DIRS    ADC_CHANNEL_1
#define CH_ID      ADC_CHANNEL_2
#define CH_CELL    ADC_CHANNEL_3
#define SAMPLES    4   /* of the current, each ms */
#define SETTLE_MS  10  /* the ID pin has 10k and 100 nF, powered when awake */
#define RAW_FULL   4095

static adc_oneshot_unit_handle_t adc;
static adc_cali_handle_t cal_low, cal_high;
static int low_full_mv;  /* voltage at full scale in the low range */
static uint32_t count;

void analog_init(void)
{
    adc_oneshot_unit_init_cfg_t u = { .unit_id = ADC_UNIT_1 };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&u, &adc));
    adc_oneshot_chan_cfg_t c = { .atten = ADC_ATTEN_DB_0, .bitwidth = ADC_BITWIDTH_12 };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, CH_CURRENT, &c));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc, CH_DIRS, &c));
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

bool analog_read(readings_t *r)
{
    if (!cal_high || low_full_mv <= 0) return false;
    int raw, sum = 0, mv;
    for (int i = 0; i < SAMPLES; i++) {
        if (adc_oneshot_read(adc, CH_CURRENT, &raw) != ESP_OK) return false;
        sum += raw;
    }
    r->shunt_uv = (uint32_t)((uint64_t)sum * (uint32_t)low_full_mv * 1000u / (RAW_FULL * SAMPLES));

    /* The cell every other time, the cartridge and the buttons in turn between. */
    static const adc_channel_t turn[] = { CH_ID, CH_CELL, CH_DIRS, CH_CELL };
    adc_channel_t ch = turn[count % 4u];
    if (adc_oneshot_get_calibrated_result(adc, ch == CH_DIRS ? cal_low : cal_high, ch, &mv) != ESP_OK || mv < 0)
        return false;
    if (ch == CH_CELL) r->cell_mv = (uint16_t)(2 * mv);
    else if (ch == CH_ID) r->id_mv = (uint16_t)mv;
    else r->dirs_mv = (uint16_t)mv; /* released is above this range, and reads as its end */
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
