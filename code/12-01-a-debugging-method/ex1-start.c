#include <stdio.h>

int main(void)
{
    int number = 0;
    int largest = 0;

    while (scanf("%d", &number) == 1) {
        if (number > largest) {
            largest = number;
        }
    }
    printf("largest %d\n", largest);
    return 0;
}
