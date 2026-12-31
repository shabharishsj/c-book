#include "ring.h"

_Static_assert((RING_SIZE & (RING_SIZE - 1)) == 0, "RING_SIZE must be a power of two");

bool ring_put(struct ring *r, char c)
{
    uint32_t in = r->in;

    if (in - r->out == RING_SIZE) {
        r->lost++;
        return false;
    }
    r->data[in % RING_SIZE] = c;        /* first the character ... */
    r->in = in + 1;                     /* ... and only then: "there is one more" */
    return true;
}

bool ring_take(struct ring *r, char *c)
{
    uint32_t out = r->out;

    if (out == r->in) {
        return false;
    }
    *c = r->data[out % RING_SIZE];
    r->out = out + 1;                   /* only now may the place be used again */
    return true;
}
