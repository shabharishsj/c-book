#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const int32_t a = 640;
    const int32_t b = -128;

    printf("%.2f %.2f\n", a / 256.0, b / 256.0);
    printf("%.2f\n", (a + b) / 256.0);
    printf("%.2f\n", a * b / 256 / 256.0);
    printf("%d\n", (int)(a * 256 / b));
    return 0;
}
