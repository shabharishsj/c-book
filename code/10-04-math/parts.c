#include <math.h>
#include <stdio.h>

int main(void)
{
    double whole = 0.0;
    double rest = modf(-3.75, &whole);
    int exponent = 0;
    double fraction = frexp(40.0, &exponent);

    printf("modf:      %.2f and %.2f\n", whole, rest);
    printf("frexp:     %.3f * 2^%d\n", fraction, exponent);
    printf("ldexp:     %.1f\n", ldexp(fraction, exponent));
    printf("copysign:  %.1f\n", copysign(5.0, -0.1));
    printf("nextafter: %.17g\n", nextafter(1.0, 2.0));
    printf("remainder: %.1f, fmod: %.1f\n",
           remainder(350.0, 360.0), fmod(350.0, 360.0));
    return 0;
}
