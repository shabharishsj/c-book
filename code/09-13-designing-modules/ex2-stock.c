#include "ex2-stock.h"

void stock_deliver(struct stock *s, int pieces)
{
    if (pieces > 0) {
        s->pieces += pieces;
    }
}

bool stock_reserve(struct stock *s, int pieces)
{
    if (pieces <= 0 || pieces > stock_free(s)) {
        return false;
    }
    s->reserved += pieces;
    return true;
}

int stock_ship(struct stock *s, int pieces)
{
    int shipped = pieces < s->reserved ? pieces : s->reserved;

    if (shipped < 0) {
        return 0;
    }
    s->pieces -= shipped;
    s->reserved -= shipped;
    return shipped;
}

int stock_free(const struct stock *s)
{
    return s->pieces - s->reserved;
}
