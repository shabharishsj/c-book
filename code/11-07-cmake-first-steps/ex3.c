#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static int plants = 5;

static bool take_plant(void)
{
    if (plants == 0) {
        return false;
    }
    plants--;
    return true;
}

int main(void)
{
    for (int i = 0; i < 3; i++) {
        if (!take_plant()) {
            fprintf(stderr, "no plants left\n");
            return EXIT_FAILURE;
        }
    }
    printf("%d left\n", plants);
    return 0;
}
