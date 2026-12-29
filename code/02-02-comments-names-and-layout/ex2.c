#include <stdio.h>

int main(void)
{
    int money = 50;
    int ticket_price = 18;

    money = money - ticket_price;
    money = money - ticket_price;    // the second ticket

    printf("%d left\n", money);
    return 0;
}
