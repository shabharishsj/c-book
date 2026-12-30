#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    bool found = false;

    for (int row = 1; row <= 3 && !found; row++) {
        for (int column = 1; column <= 3 && !found; column++) {
            if (row * column == 2) {
                printf("found: %d x %d\n", row, column);
                found = true;
            }
        }
    }
    return 0;
}
