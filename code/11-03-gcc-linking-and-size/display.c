#include <stdio.h>

extern double sensor_value;

int main(void)
{
    printf("%.1f\n", sensor_value);
    return 0;
}
