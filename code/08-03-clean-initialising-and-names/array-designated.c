#include <stdio.h>

enum { MONDAY, TUESDAY, WEDNESDAY, THURSDAY, FRIDAY, SATURDAY, SUNDAY, DAYS };

int main(void)
{
    static const int opens[DAYS] = {
        [TUESDAY] = 9,
        [WEDNESDAY] = 9,
        [SATURDAY] = 11
    };

    for (int day = 0; day < DAYS; day++) {
        printf("%d ", opens[day]);
    }
    printf("\n");
    return 0;
}
