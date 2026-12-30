#include <math.h>
#include <stdio.h>

int main(void)
{
    double temperature = NAN;    /* the sensor is broken */

    if (temperature < 20.0) {
        printf("Heating on.\n");
    } else {
        printf("Warm enough.\n");
    }
    return 0;
}
