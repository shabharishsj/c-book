#include "tally.h"

#include <stdlib.h>

struct tally {
    int count;
    int largest;
};

struct tally *tally_new(void)
{
    struct tally *t = (struct tally *)malloc(sizeof *t);

    if (t != NULL) {
        t->count = 0;
        t->largest = 0;
    }
    return t;
}

void tally_add(struct tally *t, int value)
{
    if (t->count == 0 || value > t->largest) {
        t->largest = value;
    }
    t->count++;
}

int tally_count(const struct tally *t)
{
    return t->count;
}

int tally_largest(const struct tally *t)
{
    return t->largest;
}

void tally_free(struct tally *t)
{
    free(t);
}
