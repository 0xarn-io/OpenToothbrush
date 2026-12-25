#include "bridge.h"

bridge_t bridge_compute(uint16_t duty_pm, bool reverse, uint16_t top, uint16_t blank)
{
    bridge_t b = { 0, 0, blank };
    if (duty_pm == 0) return b; /* both low: coast */
    if (duty_pm > 1000) duty_pm = 1000;
    uint16_t on = (uint16_t)((uint32_t)top * duty_pm / 1000u);
    uint16_t off = (uint16_t)(top - on);
    b.in1 = reverse ? off : top;
    b.in2 = reverse ? top : off;
    b.sample = (uint16_t)(off + (on > blank ? blank : 0));
    return b;
}
