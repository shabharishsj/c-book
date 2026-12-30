#include <stdint.h>
#include <stdio.h>

void print_bits(uint8_t pattern)
{
    for (int place = 128; place > 0; place /= 2) {
        printf("%d", pattern / place % 2);
        if (place == 16) {
            printf(" ");
        }
    }
}

int main(void)
{
    for (int n = 2; n >= -3; n--) {
        int8_t number = (int8_t)n;

        printf("%3d  ", number);
        print_bits((uint8_t)number);
        printf("  %3d\n", (uint8_t)number);
    }
    return 0;
}
