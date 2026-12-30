#include <stdio.h>

int main(void)
{
    long long people = 8'200'000'000;
    unsigned int colour = 0xFF'80'00;
    unsigned int mask = 0b1111'0000;

    printf("%lld\n", people);
    printf("%x\n", colour);
    printf("%u\n", mask);
    printf("%b\n", mask);
    return 0;
}
