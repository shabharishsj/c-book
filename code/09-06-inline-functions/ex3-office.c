#include "ex3-ticket.h"

int next_ticket(void)
{
    static int number = 0;

    number++;
    return number;
}

int office_ticket(void)
{
    return next_ticket();
}
