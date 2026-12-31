#include "say.h"

int main(void)
{
    volatile uint64_t big = 1000000000000;      /* a million millions */

    big = big / 7000000;
    say_number("result", (uint32_t)big);
    return 0;
}
