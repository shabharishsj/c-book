#include <stdio.h>

int main(void)
{
    char seat = "C";
    char row = '7';
    char quote = ''';

    printf("Seat: %d%c\n", seat, row);
    printf("Row number: %d\n", row);
    printf("It%cs yours!\n", quote);
    return 0;
}
