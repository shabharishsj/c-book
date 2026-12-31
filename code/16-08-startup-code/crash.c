#include "say.h"

int main(void)
{
    say("before\n");
    *(volatile uint32_t *)0x60000000 = 1;
    say("after\n");
    return 0;
}
