#include "ex2-id.h"

static int upcoming = 1;
static int total = 0;

int id_next(void)
{
    int id = upcoming;

    upcoming++;
    total++;
    return id;
}

void id_restart(int start)
{
    upcoming = start;
}

int id_total(void)
{
    return total;
}
