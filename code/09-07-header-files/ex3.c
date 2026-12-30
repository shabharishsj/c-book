#include <stdio.h>
#include "ex3-clock.h"
#include "ex3-clock.h"

int main(void)
{
    struct clock c = {8, 5};

    clock_print(&c);
    clock_forward(&c, 65);
    clock_print(&c);
    return 0;
}
