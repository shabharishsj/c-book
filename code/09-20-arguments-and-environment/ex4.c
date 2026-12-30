#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Hands back the index of the first text, or -1. */
static int read_options(int argc, char *argv[], const char **separator)
{
    int i = 1;

    while (i < argc && argv[i][0] == '-') {
        if (strcmp(argv[i], "--") == 0) {
            i++;
            break;
        }
        if (strcmp(argv[i], "-s") != 0 || i + 1 >= argc) {
            return -1;
        }
        *separator = argv[i + 1];
        i += 2;
    }
    return i < argc ? i : -1;
}

int main(int argc, char *argv[])
{
    const char *separator = " ";
    const char *from_environment = getenv("JOIN_SEPARATOR");

    if (from_environment != NULL) {
        separator = from_environment;
    }

    int first = read_options(argc, argv, &separator);

    if (first < 0) {
        fprintf(stderr, "Usage: join [-s SEPARATOR] [--] TEXT...\n");
        return 2;
    }
    for (int i = first; i < argc; i++) {
        printf("%s%s", i > first ? separator : "", argv[i]);
    }
    printf("\n");
    return 0;
}
