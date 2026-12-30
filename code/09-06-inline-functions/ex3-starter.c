#include <stdio.h>
#include "ex3-ticket-starter.h"

int office_ticket(void);

int main(void)
{
    printf("%d ", next_ticket());
    printf("%d ", office_ticket());
    printf("%d ", next_ticket());
    printf("%d\n", office_ticket());
    return 0;
}
