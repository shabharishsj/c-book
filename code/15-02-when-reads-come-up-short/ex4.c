#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "io.h"

enum { MOST = 1000 };

int main(int argc, char *argv[])
{
    char buffer[MOST];
    char *end = NULL;
    long size = argc == 2 ? strtol(argv[1], &end, 10) : 0;

    if (size < 1 || size > MOST || *end != '\0') {
        fprintf(stderr, "Usage: ex4 N\n");
        return 2;
    }

    ssize_t got = read_all(STDIN_FILENO, buffer, (size_t)size);

    if (got == -1) {
        perror("ex4");
        return 1;
    }
    if (got < size) {
        printf("only %zd of %ld bytes\n", got, size);
        return 1;
    }
    printf("complete: %ld bytes\n", size);
    return 0;
}
