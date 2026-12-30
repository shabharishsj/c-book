#include <stdio.h>

int main(void)
{
    int day = 1;

    while (day <= 7) {
        if (day == 3) {
            continue;
        }
        printf("day %d\n", day);
        day++;
    }
    return 0;
}
