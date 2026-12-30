#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    int *steps = malloc(4 * sizeof *steps);
    int walked = 2147483000;

    if (steps == NULL) {
        return EXIT_FAILURE;
    }
    for (int i = 0; i < 4; i++) {
        steps[i] = 300 * (i + 1);
        walked += steps[i];
    }
    printf("today: %d\n", walked);
    printf("tomorrow: %d\n", steps[4]);
    free(steps);
    return EXIT_SUCCESS;
}
