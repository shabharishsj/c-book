#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    bool found = false;

    for (int try = 1; try <= 5 && !found; try++) {
        int guess = 0;

        printf("Try %d: ", try);
        if (scanf("%d", &guess) != 1) {
            return 1;
        }
        if (guess == 7) {
            found = true;
        }
    }

    if (found) {
        printf("Yes!\n");
    } else {
        printf("The number was 7.\n");
    }
    return 0;
}
