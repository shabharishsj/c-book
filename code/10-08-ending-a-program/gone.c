#include <stdio.h>
#include <stdlib.h>

static const char *name = NULL;

static void report(void)
{
    printf("finished: %s\n", name);
}

int main(void)
{
    char text[] = "backup of my photos";

    name = text;
    if (atexit(report) != 0) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
