#include <stdio.h>

int main(void)
{
    int n = 1;
    int steps = 0;

    while (n < 50) {
        printf("%d\n", n);
        n *= 3;
        steps++;
    }
    printf("steps: %d, n: %d\n", steps, n);
    return 0;
}
