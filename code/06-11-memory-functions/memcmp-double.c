#include <math.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    double a = 0.0;
    double b = -0.0;
    double n = NAN;

    printf("0.0 == -0.0: %d, same bytes: %d\n", a == b, memcmp(&a, &b, sizeof a) == 0);
    printf("NaN == NaN:  %d, same bytes: %d\n", n == n, memcmp(&n, &n, sizeof n) == 0);
    return 0;
}
