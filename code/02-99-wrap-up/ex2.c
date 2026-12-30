#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    char station = 'C';
    int morning = 15;
    int noon = 22;
    int wind = 7;

    double average = (morning + noon) / 2.0;
    bool warm = average >= 20;

    printf("Station %c\n", station);
    printf("average: %.1f\n", average);
    printf("warm: %d\n", warm);
    printf("wind: %d m/s\n", wind);
    printf("humidity: %d%%\n", 60);
    return 0;
}
