#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: timer SECONDS\n");
        return 2;
    }

    char *end = NULL;
    unsigned long seconds = strtoul(argv[1], &end, 10);

    if (end == argv[1]) {
        fprintf(stderr, "Give a whole number from 1 to 3600.\n");
        return 2;
    }
    printf("%lu min %lu s\n", seconds / 60, seconds % 60);
    return 0;
}
