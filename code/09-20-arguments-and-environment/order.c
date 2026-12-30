#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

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

int main(int argc, char *argv[])
{
    int times = 1;                                      /* the start value */
    const char *text = getenv("SAY_TIMES");

    if (text != NULL && !parse_int(text, 1, 100, &times)) {
        fprintf(stderr, "order: SAY_TIMES=%s is not usable, ignored\n", text);
    }
    if (argc > 1 && !parse_int(argv[1], 1, 100, &times)) {
        fprintf(stderr, "order: %s is not a number from 1 to 100\n", argv[1]);
        return 2;
    }
    printf("times: %d\n", times);
    return 0;
}
