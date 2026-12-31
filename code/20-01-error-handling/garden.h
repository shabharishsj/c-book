#ifndef GARDEN_H
#define GARDEN_H

#include <stdio.h>

#include "status.h"

struct garden {
    int *history;
    FILE *log;
};

/* All or nothing: after an error, *g is empty and nothing is left open. */
MUST_USE enum status garden_start(struct garden *g);
void garden_stop(struct garden *g);

#endif
