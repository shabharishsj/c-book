#include <math.h>
#include <stdio.h>

int main(void)
{
    double hours = ceil(125 / 60.0);

    printf("%.0f hours, %.0f euros\n", hours, hours * 2.0);
    return 0;
}
