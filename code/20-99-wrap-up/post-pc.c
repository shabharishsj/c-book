#include "post.h"
#include "ring.h"

enum { PLACES = 32 };

_Static_assert(RING_SIZE_OK(PLACES), "PLACES must be a power of two");

static struct message messages[BOXES][PLACES];
static struct ring rings[BOXES];

bool post_send(enum box box, const struct message *m)
{
    unsigned int place = 0;

    if (!ring_put(&rings[box], PLACES, &place)) {
        return false;
    }
    messages[box][place] = *m;
    return true;
}

unsigned int post_lost(void)
{
    unsigned int lost = 0;

    for (int i = 0; i < BOXES; i++) {
        lost += rings[i].lost;
    }
    return lost;
}

bool post_receive(enum box box, struct message *m, uint32_t wait_ms)
{
    unsigned int place = 0;

    (void)wait_ms;
    if (!ring_take(&rings[box], PLACES, &place)) {
        return false;
    }
    *m = messages[box][place];
    return true;
}
