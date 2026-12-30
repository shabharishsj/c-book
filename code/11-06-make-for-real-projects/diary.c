#include "diary.h"

#include <stdio.h>

void print_reading(const struct reading *r)
{
    printf("%d:00, %d degrees\n", r->hour, r->degrees);
}
