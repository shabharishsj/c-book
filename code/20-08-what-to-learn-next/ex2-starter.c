#include <stdio.h>

static int days_needed(int total, int per_day)
{
    /* your code here */
    return total / per_day;
}

int main(void)
{
    printf("600 minutes, 60 a day: day %d\n", days_needed(600, 60));
    printf("2000 minutes, 45 a day: day %d\n", days_needed(2000, 45));
    return 0;
}
