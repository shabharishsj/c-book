#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 4; row++) {
        for (int column = 1; column <= 5; column++) {
            if (column + row == 6) {
                printf("O");
            } else {
                printf(".");
            }
        }
        printf("\n");
    }
    return 0;
}
