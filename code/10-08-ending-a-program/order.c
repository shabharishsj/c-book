#include <stdio.h>
#include <stdlib.h>

static void close_shop(void)
{
    printf("3. the door is locked\n");
}

static void clean_up(void)
{
    printf("2. everything is tidy\n");
}

int main(void)
{
    if (atexit(close_shop) != 0 || atexit(clean_up) != 0) {
        fprintf(stderr, "too many functions\n");
        return EXIT_FAILURE;
    }
    printf("1. main is finished\n");
    return EXIT_SUCCESS;
}
