#include <stdio.h>

#define SEATS 48;

int main(void)
{
    int free_seats = SEATS - 31;

    printf("%d\n", free_seats);
    if (free_seats < SEATS) {
        printf("something is sold\n");
    }
    return 0;
}
