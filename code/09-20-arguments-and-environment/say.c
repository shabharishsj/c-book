#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_TIMES = 100, WRONG_USE = 2 };

struct options {
    int times;
    bool upper;
};

/* Only a whole number from low to high counts. */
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

/* Hands back the index of the first text that is not an option, or -1. */
static int read_options(int argc, char *argv[], struct options *o)
{
    int i = 1;

    while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
        if (strcmp(argv[i], "--") == 0) {
            return i + 1;
        }
        if (strcmp(argv[i], "-u") == 0) {
            o->upper = true;
        } else if (strcmp(argv[i], "-n") == 0) {
            i++;                                /* the value is the next text */
            if (i >= argc || !parse_int(argv[i], 1, MAX_TIMES, &o->times)) {
                fprintf(stderr, "say: -n needs a number from 1 to %d\n", MAX_TIMES);
                return -1;
            }
        } else {
            fprintf(stderr, "say: unknown option %s\n", argv[i]);
            return -1;
        }
        i++;
    }
    return i;
}

static void print_text(const char *text, bool upper)
{
    for (; *text != '\0'; text++) {
        putchar(upper ? toupper((unsigned char)*text) : *text);     /* from ctype.h */
    }
    putchar('\n');
}

int main(int argc, char *argv[])
{
    struct options o = {.times = 1};
    int first = read_options(argc, argv, &o);

    if (first < 0 || first >= argc) {
        fprintf(stderr, "Usage: say [-n NUMBER] [-u] [--] TEXT...\n");
        return WRONG_USE;
    }
    for (int round = 0; round < o.times; round++) {
        for (int i = first; i < argc; i++) {
            print_text(argv[i], o.upper);
        }
    }
    return 0;
}
