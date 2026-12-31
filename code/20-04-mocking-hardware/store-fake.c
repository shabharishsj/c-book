#include "store.h"

static int values[STORE_SLOTS];

bool store_read(int slot, int *value)
{
    if (slot < 0 || slot >= STORE_SLOTS) {
        return false;
    }
    *value = values[slot];
    return true;
}

bool store_write(int slot, int value)
{
    if (slot < 0 || slot >= STORE_SLOTS) {
        return false;
    }
    values[slot] = value;
    return true;
}
