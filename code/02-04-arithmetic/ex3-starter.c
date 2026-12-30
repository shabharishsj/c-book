#include <stdio.h>

int main(void)
{
    int total = 0;

    total += 7;
    total += 8;
    total =+ 9;
    printf("Average: %d\n", total / 3);

    int people = 24;
    int seats = 32;
    printf("Full: %d%%\n", people / seats * 100 + 1);
    return 0;
}
