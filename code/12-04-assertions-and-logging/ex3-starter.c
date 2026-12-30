#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_NUMBERS 8

static int numbers[MAX_NUMBERS];

int main(int argc, char *argv[])
{
    int count = argc - 1;
    int sum = 0;

    assert(count <= MAX_NUMBERS);
    assert(sizeof(int) >= 4);
    for (int i = 0; i < count; i++) {
        char *end = NULL;

        assert((numbers[i] = (int)strtol(argv[i + 1], &end, 10)) != INT_MAX);
        assert(*end == '\0');
    }
    for (int i = 0; i < count; i++) {
        assert(sum + numbers[i] < INT_MAX);
        sum += numbers[i];
    }
    printf("sum %d of %d numbers\n", sum, count);
    return 0;
}
