#include <stdio.h>
#include <stdlib.h>

struct temperature_reading {
    int sensor;
    double value;
};

int main(void)
{
    struct temperature_reading readings[] = {{1, 20.5}, {2, 21.0}};
    auto first = &readings[0];
    auto copy = readings[1];
    auto result = div(17, 5);

    printf("%.1f\n", first->value);
    printf("%d %.1f\n", copy.sensor, copy.value);
    printf("%d %d\n", result.quot, result.rem);
    return 0;
}
