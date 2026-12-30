#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t a = 200;
    uint8_t b = 100;

    printf("%d\n", a + b);
    printf("%zu %zu\n", sizeof a, sizeof(a + b));
    return 0;
}
