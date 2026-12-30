#include <stdio.h>

int main(void)
{
    int a = 0;
    int b = 0;

    printf("Two numbers: ");
    if (scanf("%d %d", &a, &b) != 2) {
        printf("I need two numbers.\n");
        return 1;
    }

    printf("%d\n", a % b);
    return 0;
}
