#include <math.h>
#include <stdio.h>

int main(void)
{
    double x = -3.7;

    printf("%.0f %.0f %.0f %.0f\n", floor(x), ceil(x), trunc(x), round(x));
    printf("%.1f\n", x - floor(x));
    return 0;
}
