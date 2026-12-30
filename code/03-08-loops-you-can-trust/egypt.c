#include <stdio.h>

int main(void)
{
    int a = 13;
    int b = 24;
    int result = 0;

    while (a > 0) {
        if (a % 2 == 1) {
            result += b;
        }
        a /= 2;
        b *= 2;
    }

    printf("%d\n", result);
    return 0;
}
