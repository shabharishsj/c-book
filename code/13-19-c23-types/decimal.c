#include <stdio.h>

int main(void)
{
    double a = 0.0;
    _Decimal64 b = 0.0dd;

    for (int i = 0; i < 10; i++) {
        a += 0.1;
        b += 0.1dd;
    }
    printf("%d %d\n", a == 1.0, b == 1.0dd);
    printf("%d %d\n", (int)(1.15 * 100), (int)(1.15dd * 100));
    return 0;
}
