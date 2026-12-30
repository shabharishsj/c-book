#include <stdio.h>

int main(void)
{
    for (int row = 1; row <= 8; row++) {
        for (int column = 1; column <= 8; column++) {
            printf("%s", (row + column) % 2 == 0 ? ". " : "# ");
        }
        printf("\n");
    }
    return 0;
}
