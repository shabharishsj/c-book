#include <stdio.h>

enum { SEATS = 48, SOLD = 31, FREE_SEATS = SEATS - SOLD, GROUP_SIZE = 10 };

const double ticket_price = 9.50;
const double group_discount = 0.20;

double price_for(int tickets)
{
    double price = tickets * ticket_price;

    if (tickets >= GROUP_SIZE) {
        price *= 1.0 - group_discount;
    }
    return price;
}

int main(void)
{
    int tickets = 0;

    printf("Tickets: ");
    if (scanf("%d", &tickets) != 1 || tickets < 1) {
        return 1;
    }
    if (tickets > FREE_SEATS) {
        printf("Only %d seats left.\n", FREE_SEATS);
        return 0;
    }
    printf("%d tickets: %.2f\n", tickets, price_for(tickets));
    return 0;
}
