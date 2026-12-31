#include "capture.h"

void capture_edge(struct capture *c, uint16_t captured)
{
    if (c->valid) {
        c->period = (uint16_t)(captured - c->last);     /* right across the overflow */
    }
    c->last = captured;
    c->valid = true;
}

uint32_t capture_frequency(const struct capture *c, uint32_t beats_per_second)
{
    if (c->period == 0) {
        return 0;
    }
    return (uint32_t)(((uint64_t)beats_per_second * 10 + c->period / 2) / c->period);
}
