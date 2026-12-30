#include <limits.h>
#include <stdio.h>

int main(void)
{
    printf("int:          %d to %d\n", INT_MIN, INT_MAX);
    printf("unsigned int: 0 to %u\n", UINT_MAX);
    printf("long long:    %lld to %lld\n", LLONG_MIN, LLONG_MAX);
    printf("bits in a byte: %d\n", CHAR_BIT);
    return 0;
}
