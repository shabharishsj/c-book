#include <stdio.h>

int main(void)
{
    int number = 0;
    int sum = 0;

    printf("Number: ");
    if (scanf("%d", &number) != 1 || number < 0) {
        printf("Wrong input.\n");
        return 1;
    }

    /* Invariant: sum is the sum of all digits that have been removed */
    while (number > 0) {
        sum += number % 10;
        number /= 10;
    }

    printf("Digit sum: %d\n", sum);
    return 0;
}
