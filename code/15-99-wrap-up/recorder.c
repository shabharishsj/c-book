#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include "recorder.h"

void recorder_add(struct recorder *r, int minute, const char *format, ...)
{
    struct note *n = &r->notes[ring_put_over(&r->ring, NOTES)];
    va_list args;

    n->minute = minute;
    va_start(args, format);
    vsnprintf(n->text, sizeof n->text, format, args);
    va_end(args);
}

int recorder_count(const struct recorder *r)
{
    return (int)ring_count(&r->ring);
}

const struct note *recorder_get(const struct recorder *r, int i)
{
    assert(i >= 0);
    return &r->notes[ring_place(&r->ring, NOTES, (unsigned int)i)];
}
