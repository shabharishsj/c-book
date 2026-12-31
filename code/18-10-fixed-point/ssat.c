#include "say.h"

/* Cuts to 16 bits with sign: -32768 to 32767. */
static int32_t saturate16(int32_t value)
{
    int32_t result = 0;

    __asm__ ("ssat %0, #16, %1" : "=r" (result) : "r" (value) : "cc");
    return result;
}

int main(void)
{
    say_number("40000 becomes", (uint32_t)saturate16(40000));
    say_number("1234 becomes", (uint32_t)saturate16(1234));
    say_number("-99999 becomes minus", (uint32_t)-saturate16(-99999));
    return 0;
}
