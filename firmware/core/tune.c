#include "tune.h"

void tune_start(tune_t *t, uint16_t lo, uint16_t hi, uint16_t fallback)
{
    *t = (tune_t){ .lo = lo, .hi = hi, .fallback = fallback, .freq = lo,
                   .best_f = fallback, .best_i = UINT16_MAX };
    if (lo == 0 || hi <= lo) { t->freq = fallback; t->done = true; }
}

void tune_step(tune_t *t, bool fresh, uint16_t ma)
{
    if (t->done) return;
    if (++t->t > TUNE_SETTLE_MS && fresh) { t->sum += ma; t->n++; }
    if (t->t < TUNE_SETTLE_MS + TUNE_AVG_MS) return;

    uint16_t avg = t->n ? (uint16_t)(t->sum / t->n) : UINT16_MAX;
    if (avg < t->best_i) { t->best_i = avg; t->best_f = t->freq; }
    if (avg > t->worst_i) t->worst_i = avg;
    t->t = 0; t->n = 0; t->sum = 0;

    if (t->freq + TUNE_STEP_HZ <= t->hi) { t->freq = (uint16_t)(t->freq + TUNE_STEP_HZ); return; }

    bool clear = (uint32_t)t->best_i * 100u <= (uint32_t)t->worst_i * (100u - TUNE_MIN_DIP_PC);
    bool edge = t->best_f == t->lo || t->best_f == t->freq; /* the dip lies outside the range */
    t->freq = clear && !edge ? t->best_f : t->fallback;
    t->done = true;
}
