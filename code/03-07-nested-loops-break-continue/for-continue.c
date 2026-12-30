#include <stdio.h>

int main(void)
{
    for (int day = 1; day <= 7; day++) {
        if (day == 3) {
            continue;
        }
        printf("day %d\n", day);
    }
    return 0;
}
