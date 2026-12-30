#include <stdio.h>

#define MAX_OF(a, b)             \
    ({                           \
        __typeof__(a) max_a = (a); \
        __typeof__(b) max_b = (b); \
        max_a > max_b ? max_a : max_b; \
    })

int main(void)
{
    int i = 5;
    int larger = MAX_OF(i++, 3);

    printf("%d %d\n", larger, i);
    printf("%.1f\n", MAX_OF(1.5, 0.5));
    return 0;
}
