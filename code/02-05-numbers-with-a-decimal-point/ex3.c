#include <stdio.h>

int main(void)
{
    int total = 11;
    int count = 4;

    double average = (double)total / count;
    int rounded = (int)(average + 0.5);

    printf("Average: %.2f\n", average);
    printf("Rounded: %d\n", rounded);
    return 0;
}
