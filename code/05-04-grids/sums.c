#include <stdio.h>

enum { PEOPLE = 3, DAYS = 4 };

int main(void)
{
    int hours[PEOPLE][DAYS] = {
        {8, 7, 8, 6},
        {4, 4, 0, 4},
        {9, 8, 8, 9}
    };

    for (int p = 0; p < PEOPLE; p++) {
        int total = 0;

        for (int d = 0; d < DAYS; d++) {
            total += hours[p][d];
        }
        printf("person %d: %d hours\n", p, total);
    }

    for (int d = 0; d < DAYS; d++) {
        int total = 0;

        for (int p = 0; p < PEOPLE; p++) {
            total += hours[p][d];
        }
        printf("day %d: %d hours\n", d, total);
    }
    return 0;
}
