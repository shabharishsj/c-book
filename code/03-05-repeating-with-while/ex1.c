#include <stdio.h>

int main(void)
{
    int n = 1;
    int steps = 0;

    while (n <= 64) {
        printf("%d\n", n);
        n *= 2;
        steps++;
    }
    printf("steps: %d, n: %d\n", steps, n);
    return 0;
}
