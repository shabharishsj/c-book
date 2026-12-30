#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t n = 253;

    for (int i = 0; i < 6; i++) {
        printf("%d ", n);
        n++;
    }
    printf("\n");

    unsigned int zero = 0;
    printf("%u\n", zero - 1);
    return 0;
}
