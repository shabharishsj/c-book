#include <stdio.h>

int main(void)
{
    printf("float: %.1f\n", 21.5);
    printf("size_t: %zu\n", sizeof(int));
    printf("long long: %lld\n", 5000000000LL);
    printf("int: %5d, %-5d, %05d, %x\n", 42, 42, 42, 42);
    return 0;
}
