#include <stdio.h>

int main(void)
{
    int number = 0;
    int largest = 0;

    printf("Positive numbers, 0 to stop: ");
    while (scanf("%d", &number) == 1 && number != 0) {
        if (number > largest) {
            largest = number;
        }
        number = 0;
        if (scanf("%d", &number) != 1 || number == 0) {
            break;
        }
    }
    printf("largest: %d\n", largest);
    return 0;
}
