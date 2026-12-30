#include <stdio.h>

int table[10000000] = {0};

int main(void)
{
    printf("%d\n", table[9999999]);
    return 0;
}
