#include "store.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

#define SPACE "settings"

void store_load(settings_t *s)
{
    settings_init(s);
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase(); /* unusable as it is; only the user's choices are lost */
        e = nvs_flash_init();
    }
    nvs_handle_t h;
    if (e != ESP_OK || nvs_open(SPACE, NVS_READONLY, &h) != ESP_OK) return;
    for (unsigned i = 0; i < SET_COUNT; i++) {
        uint8_t v;
        if (nvs_get_u8(h, setting_defs[i].key, &v) == ESP_OK) settings_put(s, i, v);
    }
    nvs_close(h);
}

void store_save(const settings_t *s)
{
    nvs_handle_t h;
    esp_err_t e = nvs_open(SPACE, NVS_READWRITE, &h);
    if (e == ESP_OK) {
        for (unsigned i = 0; i < SET_COUNT && e == ESP_OK; i++)
            e = nvs_set_u8(h, setting_defs[i].key, s->chosen[i]); /* skips unchanged values */
        if (e == ESP_OK) e = nvs_commit(h);
        nvs_close(h);
    }
    if (e != ESP_OK) ESP_LOGW("store", "settings not saved: %s", esp_err_to_name(e));
}

void store_load_record(record_t *r)
{
    nvs_handle_t h;
    record_t got;
    size_t n = sizeof got;
    *r = (record_t){ .format = RECORD_FORMAT };
    if (nvs_open(SPACE, NVS_READONLY, &h) != ESP_OK) return;
    if (nvs_get_blob(h, "session", &got, &n) == ESP_OK && n == sizeof got && got.format == RECORD_FORMAT) *r = got;
    nvs_close(h);
}

void store_save_record(const record_t *r)
{
    nvs_handle_t h;
    esp_err_t e = nvs_open(SPACE, NVS_READWRITE, &h);
    if (e == ESP_OK) {
        e = nvs_set_blob(h, "session", r, sizeof *r);
        if (e == ESP_OK) e = nvs_commit(h);
        nvs_close(h);
    }
    if (e != ESP_OK) ESP_LOGW("store", "session not saved: %s", esp_err_to_name(e));
}
