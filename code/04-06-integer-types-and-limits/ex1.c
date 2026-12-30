#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 250;
    int b = a + 10;
    uint16_t c = a + 10;

    printf("%d %d %zu\n", b, c, sizeof c);
    return 0;
}
