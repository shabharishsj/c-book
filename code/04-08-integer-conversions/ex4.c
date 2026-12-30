#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    long long number = 0;

    printf("Number: ");
    if (scanf("%lld", &number) != 1) {
        return 1;
    }
    printf("int32_t: %d\n", (int32_t)number);
    printf("int16_t: %d\n", (int16_t)number);
    printf("uint8_t: %d\n", (uint8_t)number);
    printf("bool:    %d\n", (bool)number);
    return 0;
}
