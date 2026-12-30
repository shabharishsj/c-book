#include <stdio.h>

int main(void)
{
    int degrees[7] = {12, 15, 21, 24, 19, 14, 9};

    for (int day = 0; day < 7; day++) {
        printf("day %d %3d ", day + 1, degrees[day]);
        for (int i = 0; i < degrees[day]; i++) {
            printf("#");
        }
        printf("\n");
    }
    return 0;
}
