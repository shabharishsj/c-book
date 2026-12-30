#include <stdio.h>

int main(void)
{
    int total = 11;
    int count = 4;

    double average = total / count;
    int rounded = average;

    printf("Average: %.2f\n", average);
    printf("Rounded: %f\n", rounded);
    return 0;
}
