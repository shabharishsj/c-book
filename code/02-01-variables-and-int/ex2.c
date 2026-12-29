#include <stdio.h>

int main(void)
{
    int free_seats = 40;

    free_seats = free_seats - 12;
    printf("After stop 1: %d\n", free_seats);

    free_seats = free_seats - 7;
    free_seats = free_seats + 4;
    printf("After stop 2: %d\n", free_seats);
    return 0;
}
