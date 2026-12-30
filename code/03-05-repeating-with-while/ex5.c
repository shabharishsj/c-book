#include <stdio.h>

int main(void)
{
    int a = 0;
    int b = 0;

    printf("Two numbers: ");
    if (scanf("%d %d", &a, &b) != 2 || a < 1 || b < 1) {
        printf("Two positive numbers, please.\n");
        return 1;
    }

    printf("%d %d\n", a, b);
    while (b != 0) {
        int rest = a % b;
        a = b;
        b = rest;
        printf("%d %d\n", a, b);
    }

    printf("Result: %d\n", a);
    return 0;
}
