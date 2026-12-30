#include <limits.h>
#include <stdint.h>
#include <stdio.h>

_Static_assert(CHAR_BIT == 8, "this program needs bytes of 8 bits");
_Static_assert(sizeof(int) >= 4, "this program needs an int of 32 bits");
_Static_assert((-7 >> 1) == -4, "a shift to the right must keep the sign");

int main(void)
{
    printf("all assumptions are true\n");
    return 0;
}
