#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool parse_number(const char *text, int *number)
{
    char *end = NULL;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || value < 0 || value > 200) {
        return false;
    }
    *number = (int)value;
    return true;
}

int main(int argc, char *argv[])
{
    int status = 0;

    if (argc < 2) {
        fprintf(stderr, "Usage: ex4 number ...\n");
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        int number = 0;

        if (parse_number(argv[i], &number)) {
            printf("%d %s\n", number, strerror(number));
        } else {
            fflush(stdout);
            fprintf(stderr, "%s: not a number\n", argv[i]);
            status = 1;
        }
    }
    return status;
}
