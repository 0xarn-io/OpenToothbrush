#include "settings.h"

/* Bluetooth "Always" isn't offered yet: the chip has to sleep between radio signals for that,
 * which needs a real board to get right. */
const setting_def_t setting_defs[SET_COUNT] = {
    [SET_SPEED]      = { "speed", "Speed", { "Gentle", "Medium", "Normal" }, { 0, 1, 2 }, 2, 3 },
    [SET_SESSION]    = { "session", "Brush time", { "1 min", "2 min", "2.5 min" },
                         { 60000, 120000, 150000 }, 1, 3 },
    [SET_BLUETOOTH]  = { "bluetooth", "Blue tooth", { "Off", "After use", "Always" },
                         { BT_OFF, BT_AFTER_BRUSHING, BT_ALWAYS }, BT_AFTER_BRUSHING,
                         2 },
    [SET_SCREEN]     = { "screen", "Screen stays on", { "5 s", "10 s", "20 s" }, { 5000, 10000, 20000 }, 1, 3 },
    [SET_DEEP_SLEEP] = { "deepsleep", "Deep sleep", { "Never", "Nearly empty", "Always" },
                         { DEEP_NEVER, DEEP_WHEN_EMPTY, DEEP_ALWAYS }, DEEP_WHEN_EMPTY, 3 },
    /* Pressing too hard: the motor tells it too, not only the screen. */
    [SET_DIPS]       = { "dips", "Motor dips", { "Off", "On", "" }, { 0, 1, 1 }, 1, 2 },
    /* Pressure in grams, as on a kitchen scale. Oral-B's newer brushes call 0.8 to 2.5 N right, about
     * 80 to 250 g, and its older ones warn above 250 g. */
    [SET_LEAST]      = { "least", "Least press", { "50 g", "80 g", "110 g" }, { 50, 80, 110 }, 1, 3 },
    [SET_MOST]       = { "most", "Most press", { "150 g", "200 g", "250 g" }, { 150, 200, 250 }, 2, 3 },
};

void settings_init(settings_t *s)
{
    for (unsigned i = 0; i < SET_COUNT; i++) s->chosen[i] = setting_defs[i].standard;
}

bool settings_put(settings_t *s, unsigned item, unsigned option)
{
    if (item >= SET_COUNT || option >= setting_defs[item].usable) return false;
    s->chosen[item] = (uint8_t)option;
    return true;
}

bool settings_step(settings_t *s, unsigned item, int direction)
{
    if (item >= SET_COUNT) return false;
    return settings_put(s, item, (unsigned)(s->chosen[item] + (direction > 0 ? 1 : -1)));
}

uint32_t settings_value(const settings_t *s, setting_t item)
{
    return setting_defs[item].value[s->chosen[item]];
}

bool settings_deep_sleep(const settings_t *s, bool docked, uint16_t rest_mv)
{
    uint32_t when = settings_value(s, SET_DEEP_SLEEP);
    if (docked || when == DEEP_NEVER) return false;
    return when == DEEP_ALWAYS || (rest_mv && rest_mv < NEARLY_EMPTY_MV);
}

void settings_apply(const settings_t *s, app_t *a)
{
    app_set_level(a, (uint8_t)settings_value(s, SET_SPEED));
    app_set_session(a, settings_value(s, SET_SESSION));
}
