#include <stdio.h>

int main(void)
{
    int lowest = 0;
    int lowest_day = 0;

    printf("Five temperatures: ");
    for (int day = 1; day <= 5; day++) {
        int temperature = 0;

        if (scanf("%d", &temperature) != 1) {
            return 1;
        }
        if (day == 1 || temperature < lowest) {
            lowest = temperature;
            lowest_day = day;
        }
    }

    printf("%d on day %d\n", lowest, lowest_day);
    return 0;
}
