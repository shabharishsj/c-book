#include <stdio.h>

int main(void)
{
    int a = 1;

    if (a > 0) {
        int b = a + 1;
        printf("%d %d\n", a, b);
    }
    printf("%d %d\n", a, b);
    return 0;
}
