#include <math.h>
#include <stdio.h>

static const double pi = 3.14159265358979323846;

static double radians(double degrees)
{
    return degrees * pi / 180.0;
}

static double degrees(double radians)
{
    return radians * 180.0 / pi;
}

int main(void)
{
    double length = 4.0;

    for (int angle = 60; angle <= 80; angle += 5) {
        printf("%d degrees: %.2f m high, foot %.2f m from the wall\n", angle,
               length * sin(radians(angle)), length * cos(radians(angle)));
    }
    /* the other way round: which angle, if it should reach 3.8 m? */
    printf("3.8 m high: %.1f degrees\n", degrees(asin(3.8 / length)));
    return 0;
}
