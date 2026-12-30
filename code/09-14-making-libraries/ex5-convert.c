#include "ex5-convert.h"

#include <stddef.h>
#include <string.h>

enum { ENTRIES = 32, NAME = 16 };

struct entry {
    char from[NAME];
    char to[NAME];
    Conversion *function;
};

static double km_to_mile(double value)
{
    return value * 0.621371;
}

static double mile_to_km(double value)
{
    return value / 0.621371;
}

static struct entry entries[ENTRIES] = {
    {"km", "mile", km_to_mile},
    {"mile", "km", mile_to_km}
};
static size_t entry_count = 2;

static const struct entry *find(const char *from, const char *to)
{
    for (size_t i = 0; i < entry_count; i++) {
        if (strcmp(entries[i].from, from) == 0 && strcmp(entries[i].to, to) == 0) {
            return &entries[i];
        }
    }
    return NULL;
}

bool convert_add(const char *from, const char *to, Conversion *function)
{
    if (entry_count == ENTRIES || strlen(from) >= NAME || strlen(to) >= NAME
        || function == NULL || find(from, to) != NULL) {
        return false;
    }

    struct entry *e = &entries[entry_count];

    strcpy(e->from, from);
    strcpy(e->to, to);
    e->function = function;
    entry_count++;
    return true;
}

bool convert(double value, const char *from, const char *to, double *result)
{
    const struct entry *e = find(from, to);

    if (e == NULL) {
        return false;
    }
    *result = e->function(value);
    return true;
}
