#include <limits.h>
#include <stdio.h>

enum { SEATS = 48, ROWS = 6 };

_Static_assert(SEATS % ROWS == 0, "all rows must have the same length");
_Static_assert(INT_MAX >= 1000000, "this program needs an int with more than 16 bits");

int main(void)
{
    printf("%d\n", SEATS / ROWS);
    return 0;
}
