#include <stdio.h>

enum { SEATS = 48, ROWS = 6, SEATS_PER_ROW = SEATS / ROWS };

int main(void)
{
    for (int row = 1; row <= ROWS; row++) {
        for (int seat = 1; seat <= SEATS_PER_ROW; seat++) {
            printf("o ");
        }
        printf("\n");
    }
    printf("%d seats\n", SEATS);
    return 0;
}
