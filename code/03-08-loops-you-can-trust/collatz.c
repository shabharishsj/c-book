#include <stdio.h>

int main(void)
{
    int n = 0;
    int steps = 0;

    printf("Start: ");
    if (scanf("%d", &n) != 1 || n < 1 || n > 1000) {
        return 1;
    }

    while (n != 1) {
        if (n % 2 == 0) {
            n /= 2;
        } else {
            n = 3 * n + 1;
        }
        steps++;
    }
    printf("%d steps\n", steps);
    return 0;
}
