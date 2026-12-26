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

static bool load(const char *key, void *to, size_t size)
{
    nvs_handle_t h;
    size_t n = size;
    if (nvs_open(SPACE, NVS_READONLY, &h) != ESP_OK) return false;
    bool ok = nvs_get_blob(h, key, to, &n) == ESP_OK && n == size;
    nvs_close(h);
    return ok;
}

static void save(const char *key, const void *from, size_t size)
{
    nvs_handle_t h;
    esp_err_t e = nvs_open(SPACE, NVS_READWRITE, &h);
    if (e == ESP_OK) {
        e = nvs_set_blob(h, key, from, size);
        if (e == ESP_OK) e = nvs_commit(h);
        nvs_close(h);
    }
    if (e != ESP_OK) ESP_LOGW("store", "%s not saved: %s", key, esp_err_to_name(e));
}

void store_load_record(record_t *r)
{
    if (!load("session", r, sizeof *r) || r->format != RECORD_FORMAT) *r = (record_t){ .format = RECORD_FORMAT };
}
void store_save_record(const record_t *r) { save("session", r, sizeof *r); }

void store_load_calibration(calibration_t *c)
{
    if (!load("gauge", c, sizeof *c) || !calibration_valid(c)) *c = (calibration_t){ 0 };
}
void store_save_calibration(const calibration_t *c) { save("gauge", c, sizeof *c); }

uint32_t store_load_trim(void)
{
    uint32_t v;
    return load("trim", &v, sizeof v) ? v : 0;
}
void store_save_trim(uint32_t per_mille) { save("trim", &per_mille, sizeof per_mille); }

void store_load_touch(touch_store_t *t) { if (!load("touch", t, sizeof *t)) *t = (touch_store_t){ 0 }; }
void store_save_touch(const touch_store_t *t) { save("touch", t, sizeof *t); }

bool store_load_lock(void)
{
    uint8_t on;
    return load("lock", &on, sizeof on) && on;
}
void store_save_lock(bool on)
{
    uint8_t v = on;
    save("lock", &v, sizeof v);
}
