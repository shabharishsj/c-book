#include <stdio.h>

enum { MONDAY, TUESDAY, WEDNESDAY, THURSDAY, FRIDAY, SATURDAY, SUNDAY, DAYS };

int main(void)
{
    int opening_hours[DAYS] = {
        [MONDAY] = 8,
        [THURSDAY] = 11,
        [SATURDAY] = 5
    };

    for (int day = 0; day < DAYS; day++) {
        printf("%d ", opening_hours[day]);
    }
    printf("\n");
    return 0;
}
