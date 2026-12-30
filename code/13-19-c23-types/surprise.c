#include <stdio.h>

int main(void)
{
    unsigned char byte = 200;
    auto letter = 'a';
    auto sum = byte + byte;
    auto half = 1 / 2;
    unsigned int zero = 0;
    auto before = zero - 1;

    printf("%zu %zu\n", sizeof letter, sizeof sum);
    printf("%d\n", half);
    printf("%u\n", before);
    return 0;
}
