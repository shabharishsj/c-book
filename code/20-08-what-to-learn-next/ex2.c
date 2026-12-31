#include <stdio.h>

static int days_needed(int total, int per_day)
{
    int done = 0;
    int day = 0;

    while (done < total) {
        day++;
        if (day % 7 == 0) {
            continue;                   /* a Sunday, and also a lost day */
        }
        done += day % 7 == 6 ? 2 * per_day : per_day;
    }
    return day;
}

int main(void)
{
    printf("600 minutes, 60 a day: day %d\n", days_needed(600, 60));
    printf("2000 minutes, 45 a day: day %d\n", days_needed(2000, 45));
    return 0;
}
