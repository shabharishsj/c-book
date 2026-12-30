#include <stdio.h>

int main(void)
{
    int number = 19;

    printf("1s place:  %d\n", number % 2);
    number /= 2;
    printf("2s place:  %d\n", number % 2);
    number /= 2;
    printf("4s place:  %d\n", number % 2);
    number /= 2;
    printf("8s place:  %d\n", number % 2);
    number /= 2;
    printf("16s place: %d\n", number % 2);
    return 0;
}
