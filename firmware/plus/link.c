#include "link.h"
#include "ui.h"

#define SHORTEST_MS 5000u /* shorter runs are tries, not sessions */

bool link_step(link_t *l, const app_t *a, record_t *r)
{
    bool changed = false;
    if (l->open_ms) l->open_ms--;
    if (l->pair_ms) l->pair_ms--;

    if (a->state == ST_RUN) {
        l->run_ms = a->t;
        l->session_ms = a->session_ms;
        l->level = a->level;
        l->open_ms = l->pair_ms = 0;
    } else if (l->before == ST_RUN) {
        l->open_ms = LINK_AFTER_MS;
        if (l->run_ms >= SHORTEST_MS) {
            r->count++;
            r->seconds = (uint16_t)((l->run_ms + 500u) / 1000u);
            r->finished = a->state == ST_IDLE && l->run_ms + 1u >= l->session_ms;
            r->level = l->level;
            r->problem = FAULT_NONE;
            changed = true;
        }
    }
    if (a->state == ST_FAULT && l->before != ST_FAULT && r->problem != a->fault) {
        r->problem = (uint8_t)a->fault;
        changed = true;
    }
    l->before = a->state;
    return changed;
}

void link_pair(link_t *l) { l->pair_ms = LINK_PAIR_MS; }

void link_paired(link_t *l)
{
    l->pair_ms = 0;
    l->open_ms = LINK_AFTER_MS;
}

radio_t link_radio(const link_t *l, const app_t *a, const settings_t *s)
{
    if (a->state == ST_RUN || settings_value(s, SET_BLUETOOTH) == BT_OFF) return RADIO_OFF;
    return l->pair_ms ? RADIO_PAIR : l->open_ms ? RADIO_ON : RADIO_OFF;
}

static uint8_t *put(uint8_t *p, uint32_t v, int bytes)
{
    while (bytes--) { *p++ = (uint8_t)v; v >>= 8; }
    return p;
}

void link_report(uint8_t out[REPORT_BYTES], const record_t *r, uint8_t bars, uint8_t level, uint32_t age_s)
{
    out = put(out, 1, 1);
    out = put(out, bars <= BARS ? bars * 100u / BARS : 0, 1);
    out = put(out, r->problem, 1);
    out = put(out, level, 1);
    out = put(out, r->seconds, 2);
    out = put(out, r->finished, 1);
    out = put(out, r->count, 4);
    put(out, r->count ? age_s : AGE_UNKNOWN, 4);
}
