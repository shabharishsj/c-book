#include "length.h"

int lengthen(struct header *h, struct message *m)
{
    h->length = 4;
    m->length = 10;
    return h->length;
}
