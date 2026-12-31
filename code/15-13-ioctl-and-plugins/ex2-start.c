#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: ex2 NAME X\n");
        return 2;
    }

    double x = strtod(argv[2], NULL);

    /* TODO */
    printf("%s(%g) = %.4f\n", argv[1], x, 0.0);
    return 0;
}
