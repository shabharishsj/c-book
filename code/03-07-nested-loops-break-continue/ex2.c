#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 5; row++) {
        for (int column = 1; column <= 5; column++) {
            printf("%4d", row * column);
        }
        printf("\n");
    }
    return 0;
}
