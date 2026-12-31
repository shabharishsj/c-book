#include "store.h"

#include <stdio.h>

static bool file_name(int slot, char *name, size_t size)
{
    if (slot < 0 || slot >= STORE_SLOTS) {
        return false;
    }
    snprintf(name, size, "slot-%d.txt", slot);
    return true;
}

bool store_read(int slot, int *value)
{
    char name[20];

    if (!file_name(slot, name, sizeof name)) {
        return false;
    }

    FILE *file = fopen(name, "r");

    if (file == NULL) {
        return false;
    }

    bool ok = fscanf(file, "%9d", value) == 1;

    fclose(file);
    return ok;
}

bool store_write(int slot, int value)
{
    char name[20];

    if (!file_name(slot, name, sizeof name)) {
        return false;
    }

    FILE *file = fopen(name, "w");

    if (file == NULL) {
        return false;
    }

    bool ok = fprintf(file, "%d\n", value) > 0;

    return fclose(file) == 0 && ok;
}
