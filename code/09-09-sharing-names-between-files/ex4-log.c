#include "ex4-log.h"

#include <stdio.h>

enum { KEPT = 3, LENGTH = 40 };

static char messages[KEPT][LENGTH];
static int total;

void log_add(const char *text)
{
    snprintf(messages[total % KEPT], LENGTH, "%s", text);
    total++;
}

int log_total(void)
{
    return total;
}

void log_print(void)
{
    int first = total > KEPT ? total - KEPT : 0;

    for (int i = first; i < total; i++) {
        printf("%d: %s\n", i + 1, messages[i % KEPT]);
    }
}
