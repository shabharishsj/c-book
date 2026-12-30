#include <stdio.h>
#include <stdlib.h>

static void load(void)
{
    printf("load ... ");
}

static void calculate(void)
{
    printf("calculate ... ");
    abort();                    /* a crash, somewhere in here */
}

int main(void)
{
    fprintf(stderr, "start\n");
    load();
    calculate();
    return 0;
}
