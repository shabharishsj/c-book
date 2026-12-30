#include <stdio.h>

#define SAFETY_CHECK 1

int main(void)
{
    int pressure = 900;

#if SAFTEY_CHECK
    if (pressure > 500) {
        printf("Valve open!\n");
        return 1;
    }
#endif
    printf("Running at %d.\n", pressure);
    return 0;
}
