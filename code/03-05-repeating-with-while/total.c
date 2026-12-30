#include <stdio.h>

int main(void)
{
    int total = 0;
    int number = 1;

    while (number != 0) {
        printf("Number (0 to stop): ");
        if (scanf("%d", &number) != 1) {
            printf("That is not a number.\n");
            return 1;
        }
        total += number;
    }

    printf("Total: %d\n", total);
    return 0;
}
