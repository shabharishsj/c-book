#include <stdio.h>

#define SEATS 48
#define TICKET_PRICE 9.50
#define CINEMA "Lumiere"

int main(void)
{
    printf("%s: %.2f\n", CINEMA, SEATS * TICKET_PRICE);
    return 0;
}
