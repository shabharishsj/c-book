#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: timer SECONDS\n");
        return 2;
    }

    char *end = NULL;
    long seconds = strtol(argv[1], &end, 10);

    if (end == argv[1] || *end != '\0' || seconds < 1 || seconds > 3600) {
        fprintf(stderr, "Give a whole number from 1 to 3600.\n");
        return 2;
    }
    printf("%ld min %ld s\n", seconds / 60, seconds % 60);
    return 0;
}
