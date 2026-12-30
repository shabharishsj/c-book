#include <stdio.h>

int main(void)
{
    int humidity = 60;
    int wind = 12;

    printf("Temperature: %.1f degrees\n", 18.5);
    printf("Humidity: %d%%\n", humidity);
    printf("Wind: %d km/h from the %s\n", wind, "west");
    return 0;
}
