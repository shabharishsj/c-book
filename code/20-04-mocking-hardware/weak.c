#include <stdio.h>

int sensor(void);
void show(void);

__attribute__((weak)) int sensor(void)
{
    return -999;                /* the real one would ask the hardware */
}

void show(void)
{
    printf("%d\n", sensor());
}
