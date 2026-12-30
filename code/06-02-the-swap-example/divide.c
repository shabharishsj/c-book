#include <stdbool.h>
#include <stdio.h>

bool divide(int number, int by, int *quotient, int *remainder)
{
    if (by == 0) {
        return false;
    }
    *quotient = number / by;
    *remainder = number % by;
    return true;
}

int main(void)
{
    int q = 0;
    int r = 0;

    if (divide(17, 5, &q, &r)) {
        printf("17 / 5 is %d, remainder %d\n", q, r);
    }
    if (!divide(17, 0, &q, &r)) {
        printf("17 / 0 is not possible\n");
    }
    return 0;
}
