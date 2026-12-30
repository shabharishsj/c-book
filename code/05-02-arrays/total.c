#include <stdio.h>

enum { DAYS = 7 };

int main(void)
{
    int degrees[DAYS] = {12, 15, 21, 24, 19, 14, 9};
    int total = 0;
    int warm_days = 0;

    for (int i = 0; i < DAYS; i++) {
        total += degrees[i];
        if (degrees[i] >= 20) {
            warm_days++;
        }
    }
    printf("average %.1f, %d warm days\n", (double)total / DAYS, warm_days);
    return 0;
}
