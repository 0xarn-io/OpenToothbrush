/* Reading needs a paired phone. Pairing only works after the user has opened it with the
 * touch pads, and needs the code shown on the display. */
#include "radio.h"
#include "esp_bt.h"
#include "esp_log.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "host/ble_store.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include <string.h>

#define NAME  "Open Toothbrush"
#define POWER ESP_PWR_LVL_N0   /* 0 dBm: the phone is in the same room */

void ble_store_config_init(void); /* in NimBLE, without a header */

static const char *TAG = "radio";
/* 6820bd24-0f5f-47b1-9320-e1d59b117764 and e18a1fc4-d398-405c-96d7-fb3d6876a936 */
static const ble_uuid128_t service_id = BLE_UUID128_INIT(
    0x64, 0x77, 0x11, 0x9b, 0xd5, 0xe1, 0x20, 0x93, 0xb1, 0x47, 0x5f, 0x0f, 0x24, 0xbd, 0x20, 0x68);
static const ble_uuid128_t report_id = BLE_UUID128_INIT(
    0x36, 0xa9, 0x76, 0x68, 0x3d, 0xfb, 0xd7, 0x96, 0x5c, 0x40, 0x98, 0xd3, 0xc4, 0x1f, 0x8a, 0xe1);

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t report[REPORT_BYTES];
static uint32_t pair_code;
static pair_t pair;
static volatile radio_t wanted;
static volatile bool running, ready;
static TaskHandle_t task;
static SemaphoreHandle_t host_ended;
static uint8_t own_address;

static void set_pair(pair_t p, uint32_t code)
{
    portENTER_CRITICAL(&lock);
    pair = p;
    pair_code = code;
    portEXIT_CRITICAL(&lock);
}

static int on_read(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *c, void *arg)
{
    (void)conn; (void)attr; (void)arg;
    uint8_t copy[REPORT_BYTES];
    if (c->op != BLE_GATT_ACCESS_OP_READ_CHR) return BLE_ATT_ERR_UNLIKELY;
    portENTER_CRITICAL(&lock);
    memcpy(copy, report, sizeof copy);
    portEXIT_CRITICAL(&lock);
    return os_mbuf_append(c->om, copy, sizeof copy) ? BLE_ATT_ERR_INSUFFICIENT_RES : 0;
}

static const struct ble_gatt_svc_def services[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &service_id.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &report_id.u,
                .access_cb = on_read,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_READ_ENC | BLE_GATT_CHR_F_READ_AUTHEN,
            },
            { 0 },
        },
    },
    { 0 },
};

static int on_event(struct ble_gap_event *e, void *arg);

static void advertise(void)
{
    if (!ready || wanted == RADIO_OFF) return;
    struct ble_hs_adv_fields f = {
        .flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP,
        .name = (const uint8_t *)NAME, .name_len = sizeof NAME - 1, .name_is_complete = 1,
    };
    struct ble_gap_adv_params p = { .conn_mode = BLE_GAP_CONN_MODE_UND, .disc_mode = BLE_GAP_DISC_MODE_GEN };
    int e = ble_gap_adv_set_fields(&f);
    if (!e) e = ble_gap_adv_start(own_address, NULL, BLE_HS_FOREVER, &p, on_event, NULL);
    if (e && e != BLE_HS_EALREADY) ESP_LOGW(TAG, "not advertising: %d", e);
}

static void show_code(uint16_t conn, uint8_t action)
{
    struct ble_sm_io io = { .action = BLE_SM_IOACT_DISP, .passkey = esp_random() % 1000000u };
    if (wanted != RADIO_PAIR || action != BLE_SM_IOACT_DISP) {
        ble_gap_terminate(conn, BLE_ERR_AUTH_FAIL);
        return;
    }
    set_pair(PAIR_CODE, io.passkey);
    if (ble_sm_inject_io(conn, &io)) ble_gap_terminate(conn, BLE_ERR_AUTH_FAIL);
}

static int on_event(struct ble_gap_event *e, void *arg)
{
    (void)arg;
    struct ble_gap_conn_desc d;
    switch (e->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (e->connect.status) advertise();
        else if (wanted == RADIO_OFF) ble_gap_terminate(e->connect.conn_handle, BLE_ERR_REM_USER_CONN_TERM);
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        advertise();
        break;
    case BLE_GAP_EVENT_PASSKEY_ACTION:
        show_code(e->passkey.conn_handle, e->passkey.params.action);
        break;
    case BLE_GAP_EVENT_ENC_CHANGE:
        if (ble_gap_conn_find(e->enc_change.conn_handle, &d)) break;
        if (e->enc_change.status == 0 && d.sec_state.authenticated) {
            if (wanted == RADIO_PAIR) set_pair(PAIR_DONE, 0);
        } else {
            /* A phone that skips the code gets nothing, and isn't remembered. */
            if (e->enc_change.status == 0) ble_store_util_delete_peer(&d.peer_id_addr);
            if (wanted == RADIO_PAIR) set_pair(PAIR_FAILED, 0);
            ble_gap_terminate(e->enc_change.conn_handle, BLE_ERR_AUTH_FAIL);
        }
        break;
    case BLE_GAP_EVENT_REPEAT_PAIRING:
        /* The phone forgot us. It may pair again, but only with the user's consent. */
        if (wanted != RADIO_PAIR) return BLE_GAP_REPEAT_PAIRING_IGNORE;
        if (ble_gap_conn_find(e->repeat_pairing.conn_handle, &d) == 0) ble_store_util_delete_peer(&d.peer_id_addr);
        return BLE_GAP_REPEAT_PAIRING_RETRY;
    default:
        break;
    }
    return 0;
}

static void on_ready(void)
{
    if (ble_hs_util_ensure_addr(0) || ble_hs_id_infer_auto(0, &own_address)) return;
    ready = true;
    advertise();
}

static void on_reset(int reason)
{
    ready = false;
    ESP_LOGW(TAG, "reset: %d", reason);
}

static void host(void *arg)
{
    (void)arg;
    nimble_port_run(); /* until nimble_port_stop() */
    xSemaphoreGive(host_ended);
    nimble_port_freertos_deinit();
}

static bool start(void)
{
    if (nimble_port_init() != ESP_OK) return false;
    ble_hs_cfg.sync_cb = on_ready;
    ble_hs_cfg.reset_cb = on_reset;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr; /* full: forget the oldest phone */
    ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_DISP_ONLY;
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_mitm = 1;
    ble_hs_cfg.sm_sc = 1;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    int e = ble_gatts_count_cfg(services);
    if (!e) e = ble_gatts_add_svcs(services);
    if (!e) e = ble_svc_gap_device_name_set(NAME);
    if (e) {
        ESP_LOGE(TAG, "start: %d", e);
        nimble_port_deinit();
        return false;
    }
    ble_store_config_init();
    esp_ble_tx_power_set_enhanced(ESP_BLE_ENHANCED_PWR_TYPE_DEFAULT, 0, POWER);
    esp_ble_tx_power_set_enhanced(ESP_BLE_ENHANCED_PWR_TYPE_ADV, 0, POWER);
    nimble_port_freertos_init(host);
    return true;
}

static void stop(void)
{
    ready = false;
    if (nimble_port_stop() == 0) { /* also ends connections and advertising */
        xSemaphoreTake(host_ended, portMAX_DELAY);
        nimble_port_deinit();
    }
}

static void manage(void *arg)
{
    (void)arg;
    radio_t now = RADIO_OFF;
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        radio_t next = wanted;
        if (next == now) continue;
        if (now == RADIO_OFF) {
            running = true;
            if (!start()) {
                running = false;
                if (next == RADIO_PAIR) set_pair(PAIR_FAILED, 0);
                now = next; /* no second try until it has been switched off */
                continue;
            }
        } else if (next == RADIO_OFF && running) {
            stop();
            running = false;
        }
        now = next;
        portENTER_CRITICAL(&lock);
        if (next != RADIO_PAIR && (pair == PAIR_WAITING || pair == PAIR_CODE)) pair = PAIR_FAILED;
        portEXIT_CRITICAL(&lock);
    }
}

void radio_init(void)
{
    host_ended = xSemaphoreCreateBinary();
    assert(host_ended);
    BaseType_t made = xTaskCreate(manage, "radio", 4096, NULL, 4, &task);
    assert(made == pdPASS);
}

void radio_want(radio_t r)
{
    if (r == wanted) return;
    wanted = r;
    xTaskNotifyGive(task);
}

bool radio_is_off(void) { return wanted == RADIO_OFF && !running; }

void radio_report(const uint8_t next[REPORT_BYTES])
{
    portENTER_CRITICAL(&lock);
    memcpy(report, next, sizeof report);
    portEXIT_CRITICAL(&lock);
}

pair_t radio_pairing(uint32_t *code)
{
    portENTER_CRITICAL(&lock);
    pair_t p = pair;
    *code = pair_code;
    portEXIT_CRITICAL(&lock);
    return p;
}

void radio_set_pairing(pair_t p) { set_pair(p, 0); }
