#include <stdio.h>

int main(void)
{
    int number = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1) {
        return 1;
    }

    for (int i = 1; i <= 10; i++) {
        printf("%2d x %2d = %3d\n", i, number, i * number);
    }
    return 0;
}
