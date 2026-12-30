#include <stdio.h>

int main(void)
{
    for (int day = 1; day <= 7; day++) {
        if (day == 3 || day == 6) {
            continue;
        }
        printf("day %d: training\n", day);
    }
    return 0;
}
