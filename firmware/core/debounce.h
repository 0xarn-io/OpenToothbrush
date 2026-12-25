#ifndef DEBOUNCE_H
#define DEBOUNCE_H
#include "types.h"
typedef struct { bool state; uint16_t count; } debounce_t;

/* Call every ms. True on the step where the filtered state changes. */
static inline bool debounce(debounce_t *d, bool raw, uint16_t ms)
{
    if (raw == d->state) { d->count = 0; return false; }
    if (++d->count < ms) return false;
    d->state = raw;
    d->count = 0;
    return true;
}
#endif
