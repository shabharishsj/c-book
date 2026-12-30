#include <stdio.h>

#define LARGER(result, a, b)                            \
    do {                                                \
        auto larger_a = (a);                            \
        auto larger_b = (b);                            \
        (result) = larger_a > larger_b ? larger_a : larger_b; \
    } while (0)

int main(void)
{
    int i = 4;
    int j = 9;
    int biggest = 0;
    double warmest = 0.0;

    LARGER(biggest, i++, j++);
    LARGER(warmest, 20.25, 19.5);
    printf("%d %d %d\n", biggest, i, j);
    printf("%.2f\n", warmest);
    return 0;
}
