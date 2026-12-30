#include <limits.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    printf("INT_MAX    %d\n", INT_MAX);
    printf("LONG_MAX   %ld\n", LONG_MAX);
    printf("CHAR_MIN   %d\n", CHAR_MIN);
    printf("INT16_MAX  %d\n", INT16_MAX);
    printf("UINT32_MAX %lu\n", (unsigned long)UINT32_MAX);
    printf("SIZE_MAX   %zu\n", SIZE_MAX);
    return 0;
}
