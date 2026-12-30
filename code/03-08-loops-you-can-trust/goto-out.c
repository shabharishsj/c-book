#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 9; row++) {
        for (int column = 1; column <= 9; column++) {
            if (row * column == 42) {
                printf("%d x %d\n", row, column);
                goto found;
            }
        }
    }
    printf("nothing found\n");

found:
    printf("end\n");
    return 0;
}
