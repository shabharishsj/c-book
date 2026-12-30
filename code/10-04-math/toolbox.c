#include <math.h>
#include <stdio.h>

int main(void)
{
    printf("square root of 2     %.4f\n", sqrt(2.0));
    printf("cube root of 27      %.4f\n", cbrt(27.0));
    printf("2 to the power of 10 %.4f\n", pow(2.0, 10.0));
    printf("sides 3 and 4        %.4f\n", hypot(3.0, 4.0));
    printf("without a sign       %.4f\n", fabs(-7.25));
    printf("rest of 7.5 / 2      %.4f\n", fmod(7.5, 2.0));
    printf("larger of the two    %.4f\n", fmax(1.5, -9.0));
    return 0;
}
