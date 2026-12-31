#include <stdint.h>
#include <stdio.h>

typedef int16_t q8;

static q8 q8_mul(q8 a, q8 b)
{
    /* TODO */
    return (q8)(a * b);
}

static q8 q8_div(q8 a, q8 b)
{
    /* TODO */
    return b == 0 ? 0 : (q8)(a / b);
}

int main(void)
{
    printf("%d %d %d\n", q8_mul(384, 576), q8_mul(-384, 1), q8_mul(25600, 512));
    printf("%d %d %d\n", q8_div(256, 768), q8_div(-25600, 64), q8_div(-1, 0));
    return 0;
}
