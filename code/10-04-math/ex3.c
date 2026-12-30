#include <math.h>
#include <stdio.h>

int main(void)
{
    const double pi = 3.14159265358979323846;
    double length = 6.0;
    double height = 0.5;
    double angle_rad = asin(height / length);
    double angle_deg = angle_rad * 180.0 / pi;
    double ground = length * cos(angle_rad);
    long rounded = lround(angle_deg);

    printf("angle %.1f degrees\n", angle_deg);
    printf("%.2f m on the ground\n", ground);
    printf("rounded: %ld degrees\n", rounded);
    return 0;
}
