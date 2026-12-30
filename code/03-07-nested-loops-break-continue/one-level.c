#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 3; row++) {
        for (int column = 1; column <= 3; column++) {
            if (row * column == 2) {
                printf("found: %d x %d\n", row, column);
                break;
            }
        }
    }
    return 0;
}
