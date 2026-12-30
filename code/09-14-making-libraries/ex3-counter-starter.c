#include "ex3-counter-starter.h"

#include <stdio.h>
#include <stdlib.h>

int maximum;

void init(int limit)
{
    value = 0;
    maximum = limit;
}

int add(void)
{
    if (value == maximum) {
        printf("limit reached\n");
        exit(0);
    }
    value++;
    return value;
}
