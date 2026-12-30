#include <stdio.h>
#include <stdlib.h>

static void read_settings(void)
{
    printf("reading settings\n");
    fprintf(stderr, "no settings, giving up\n");
    exit(EXIT_FAILURE);
}

static void start(void)
{
    read_settings();
    printf("never printed\n");
}

int main(void)
{
    start();
    printf("never printed either\n");
    return EXIT_SUCCESS;
}
