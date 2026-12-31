#include <assert.h>
#include "ring.h"

unsigned int ring_count(const struct ring *r)
{
    return r->in - r->out;
}

bool ring_put(struct ring *r, unsigned int size, unsigned int *place)
{
    if (ring_count(r) == size) {
        r->lost++;
        return false;
    }
    *place = r->in % size;
    r->in++;
    return true;
}

unsigned int ring_put_over(struct ring *r, unsigned int size)
{
    if (ring_count(r) == size) {
        r->out++;
        r->lost++;
    }

    unsigned int place = r->in % size;

    r->in++;
    return place;
}

bool ring_take(struct ring *r, unsigned int size, unsigned int *place)
{
    if (ring_count(r) == 0) {
        return false;
    }
    *place = r->out % size;
    r->out++;
    return true;
}

unsigned int ring_place(const struct ring *r, unsigned int size, unsigned int number)
{
    assert(number < ring_count(r));
    return (r->out + number) % size;
}
