/* The whole toothbrush as one function of time and inputs. No hardware access. */
#ifndef APP_H
#define APP_H
#include "cartridge.h"
#include "debounce.h"
#include "tune.h"
#include "types.h"

typedef enum { ST_BOOT, ST_IDLE, ST_RUN, ST_CHARGE, ST_FAULT, ST_SLEEP } state_t;

typedef struct {
    state_t state;
    wake_t wake;
    fault_t fault;
    uint32_t t;            /* ms in this state */
    debounce_t button, dock;

    uint32_t vref_avg, i_avg; /* filtered, x16 */
    uint16_t batt_mv, i_ma, duty_pm;
    int16_t temp_c;
    uint16_t sense_lost;

    uint8_t level;         /* 0..LEVELS-1 */
    uint32_t session_ms;   /* of this session */
    uint32_t next_session_ms;
    const cartridge_t *cart;
    tune_t tune;
    uint32_t zero_sum;
    uint16_t i_zero, zero_n;
    uint16_t ramp;         /* 0..CFG_RAMP_MS */
    uint16_t start_t;      /* ms since the last start or pause, up to CFG_START_MS */
    uint16_t trim_pm;      /* for this motor; 1000 = as in the table */
    bool dip;              /* wanted now */
    uint16_t dip_pm;       /* 0..CFG_DIP_PM */
    uint16_t settle_t;     /* ms left until the readings have settled after a dip */
    uint16_t hard_n, stall_t, open_t, low_t, crit_t, env_t;
    uint32_t on_ms;        /* mirrors the guard's running total */
    uint16_t off_ms;
    bool start_req, low_batt, pressing;

    uint32_t charge_ms;
    uint32_t rest_ms;      /* docked and not charging */
    bool charge_hold;      /* too hot or cold */
} app_t;

void app_init(app_t *a, wake_t wake);
/* Optional. Without these calls it runs at the highest level for CFG_SESSION_MS. Values
 * out of range are refused. The level acts at once, the length from the next start. */
bool app_set_level(app_t *a, uint8_t level);
bool app_set_session(app_t *a, uint32_t ms);
/* Corrects the voltage of a DRIVE_DC motor. Between CFG_TRIM_MIN and CFG_TRIM_MAX per mille, else refused. */
bool app_set_trim(app_t *a, uint16_t per_mille);
/* While true the motor runs slower for the user to feel, but never stops. Every limit still
 * applies. Ignored while starting. */
void app_set_dip(app_t *a, bool dip);
bool app_steady(const app_t *a); /* running, and neither starting, in a pause nor in a dip */
void app_step(app_t *a, const in_t *in, out_t *out); /* every 1 ms */
#endif
