#include <stdio.h>

int main(void)
{
    printf("step 1\n");
    printf("step 2");
    *(volatile int *)0x60000000 = 1;    /* nobody lives here: crash */
    printf("step 3\n");
    return 0;
}
