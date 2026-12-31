#include "samples.h"

#include <assert.h>

void samples_clear(struct samples *s)
{
    *s = (struct samples){.lowest = INT_MAX, .highest = SAMPLE_MISSING};
}

void samples_add(struct samples *s, int tenths)
{
    s->values[s->count % SAMPLES] = tenths;
    s->count++;
    if (tenths == SAMPLE_MISSING) {
        return;
    }
    s->lowest = tenths < s->lowest ? tenths : s->lowest;
    s->highest = tenths > s->highest ? tenths : s->highest;
}

int samples_stored(const struct samples *s)
{
    return s->count < SAMPLES ? (int)s->count : SAMPLES;
}

int samples_get(const struct samples *s, int i)
{
    assert(i >= 0 && i < samples_stored(s));
    return s->values[(s->count - (unsigned int)samples_stored(s) + (unsigned int)i) % SAMPLES];
}
