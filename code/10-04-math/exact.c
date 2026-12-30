#include <math.h>
#include <stdio.h>

int main(void)
{
    double tiny = 1e-17;
    double big = 1e200;
    double right_angle = 90.0;

    printf("log(1 + x)  %g   log1p(x)  %g\n", log(1.0 + tiny), log1p(tiny));
    printf("sqrt(...)   %g hypot     %g\n", sqrt(big * big + big * big),
           hypot(big, big));
    printf("point (-1, 1): atan %.0f, atan2 %.0f degrees\n",
           atan(1.0 / -1.0) / acos(0.0) * right_angle,
           atan2(1.0, -1.0) / acos(0.0) * right_angle);
    return 0;
}
