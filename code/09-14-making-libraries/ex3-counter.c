#include "ex3-counter.h"

bool counter_add(struct counter *c)
{
    if (c->value >= c->limit) {
        return false;
    }
    c->value++;
    return true;
}

int counter_value(const struct counter *c)
{
    return c->value;
}
