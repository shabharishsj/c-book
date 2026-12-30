#include <stdint.h>
#include <stdio.h>

int main(void)
{
    uint8_t small = 250;
    int normal = 7;
    long long big = 3;

    printf("%d\n", small + 10);
    printf("%d\n", normal / 2);
    printf("%.1f\n", normal / 2.0);
    printf("%zu\n", sizeof(normal * big));
    printf("%zu\n", sizeof(small + small));
    return 0;
}
