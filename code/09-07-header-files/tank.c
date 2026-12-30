#include "tank.h"

bool tank_fill(struct tank *t, int litres)
{
    if (litres < 0 || litres > t->capacity - t->litres) {
        return false;
    }
    t->litres += litres;
    return true;
}

int tank_percent(const struct tank *t)
{
    return t->litres * 100 / t->capacity;
}
