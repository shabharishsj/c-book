#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct options {
    int width;
    char character;
};

static bool parse_int(const char *text, int low, int high, int *result)
{
    char *end = NULL;

    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || errno != 0 || value < low || value > high) {
        return false;
    }
    *result = (int)value;
    return true;
}

/* false if anything is wrong. */
static bool read_options(int argc, char *argv[], struct options *o)
{
    for (int i = 1; i < argc; i += 2) {
        /* your code here: argv[i] is the option, argv[i + 1] its value */
    }
    return true;
}

int main(int argc, char *argv[])
{
    struct options o = {.width = 10, .character = '-'};

    if (!read_options(argc, argv, &o)) {
        fprintf(stderr, "Usage: line [-w NUMBER] [-c CHARACTER]\n");
        return 2;
    }
    for (int i = 0; i < o.width; i++) {
        putchar(o.character);
    }
    putchar('\n');
    return 0;
}
