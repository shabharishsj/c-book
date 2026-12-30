#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void slow_list(void)
{
    printf("[atexit] ");
}

static void short_list(void)
{
    fprintf(stderr, "[at_quick_exit] ");
}

int main(int argc, char *argv[])
{
    const char *way = argc == 2 ? argv[1] : "return";

    if (atexit(slow_list) != 0 || at_quick_exit(short_list) != 0) {
        return EXIT_FAILURE;
    }
    printf("text in the buffer ");
    if (strcmp(way, "exit") == 0) {
        exit(0);
    }
    if (strcmp(way, "quick") == 0) {
        quick_exit(0);
    }
    if (strcmp(way, "_Exit") == 0) {
        _Exit(0);
    }
    if (strcmp(way, "abort") == 0) {
        abort();
    }
    return 0;
}
