#include <math.h>
#include <stdio.h>

int main(void)
{
    const double pi = 3.14159265358979323846;
    double length = 6.0;
    double height = 0.5;
    double angle = asin(height / length);
    double ground = length * cos(angle * pi / 180);
    int rounded = (int)(angle * 180 / pi);

    printf("angle %.1f degrees\n", angle);
    printf("%.2f m on the ground\n", ground);
    printf("rounded: %d degrees\n", rounded);
    return 0;
}
