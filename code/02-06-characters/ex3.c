#include <stdio.h>

int main(void)
{
    char seat = 'C';
    char row = '7';
    char quote = '\'';

    printf("Seat: %c%c\n", seat, row);
    printf("Row number: %d\n", row - '0');
    printf("It%cs yours!\n", quote);
    return 0;
}
