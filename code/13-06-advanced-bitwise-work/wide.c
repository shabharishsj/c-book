#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint64_t flag = 1 << 40;

    printf("%llu\n", (unsigned long long)flag);
    return 0;
}
