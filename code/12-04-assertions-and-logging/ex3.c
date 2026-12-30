#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define LARGEST 1000000

_Static_assert(INT_MAX / 2 > LARGEST, "int is too small for this program");

static bool parse(const char *text, int *result)
{
    char *end = NULL;
    long number = strtol(text, &end, 10);

    if (end == text || *end != '\0' || number < -LARGEST || number > LARGEST) {
        return false;
    }
    *result = (int)number;
    return true;
}

static bool add(int *sum, int number)
{
    if ((number > 0 && *sum > INT_MAX - number)
        || (number < 0 && *sum < INT_MIN - number)) {
        return false;
    }
    *sum += number;
    return true;
}

int main(int argc, char *argv[])
{
    int sum = 0;

    for (int i = 1; i < argc; i++) {
        int number = 0;

        if (!parse(argv[i], &number)) {
            fprintf(stderr, "not a number: %s\n", argv[i]);
            return 2;
        }
        if (!add(&sum, number)) {
            fprintf(stderr, "too large\n");
            return 1;
        }
    }
    printf("sum %d of %d numbers\n", sum, argc - 1);
    return 0;
}
