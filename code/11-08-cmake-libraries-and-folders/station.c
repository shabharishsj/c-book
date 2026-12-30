#include <stdio.h>

#include "climate.h"

int main(void)
{
    printf("drops form below %.1f degrees\n", dew_point(21.0, 55.0));
    return 0;
}
