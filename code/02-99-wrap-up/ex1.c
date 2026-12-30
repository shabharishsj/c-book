#include <stdio.h>

/* Converts five fixed values into other units. */
int main(void)
{
    int height_cm = 175;
    double celsius = 21.5;
    int total_minutes = 1000;
    double distance_km = 42.195;    // a marathon
    int byte = 200;

    double all_inches = height_cm / 2.54;
    int feet = (int)(all_inches / 12);
    double inches = all_inches - feet * 12;

    double fahrenheit = celsius * 9.0 / 5.0 + 32.0;
    double miles = distance_km / 1.609344;

    printf("UNIT CONVERTER\n");
    printf("--------------------------------------\n");
    printf("%-13s%d cm = %d ft %.1f in\n", "Height", height_cm, feet, inches);
    printf("%-13s%.1f C = %.1f F\n", "Temperature", celsius, fahrenheit);
    printf("%-13s%d min = %d h %d min\n", "Time", total_minutes, total_minutes / 60, total_minutes % 60);
    printf("%-13s%.3f km = %.2f miles\n", "Distance", distance_km, miles);
    printf("%-13s%d = 0x%02x\n", "Byte", byte, byte);
    return 0;
}
