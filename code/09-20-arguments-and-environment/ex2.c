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
        if (i + 1 >= argc) {
            return false;
        }

        const char *value = argv[i + 1];

        if (strcmp(argv[i], "-w") == 0) {
            if (!parse_int(value, 1, 60, &o->width)) {
                return false;
            }
        } else if (strcmp(argv[i], "-c") == 0) {
            if (strlen(value) != 1) {
                return false;
            }
            o->character = value[0];
        } else {
            return false;
        }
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
