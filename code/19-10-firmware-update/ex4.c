#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 1000000 };

static bool received[MOST];

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long size = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    long long sum = 0;
    long count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || size < 1 || size > MOST) {
        fprintf(stderr, "Usage: ex4 SIZE\n");
        return 2;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        char rest[2] = "";
        long offset = 0;
        long length = 0;

        if (sscanf(line, "%ld %ld %1s", &offset, &length, rest) != 2 || offset < 0 || offset >= size
            || length < 1 || length > size - offset) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        sum += length;
        for (long i = offset; i < offset + length; i++) {
            count += !received[i];
            received[i] = true;
        }
    }
    for (long i = 0; i < size; i++) {
        long begin = i;

        while (i < size && !received[i]) {
            i++;
        }
        if (i > begin) {
            printf("missing %ld to %ld\n", begin, i - 1);
        }
    }
    printf("received %ld of %ld bytes, %lld too many\n", count, size, sum - count);
    return count == size ? 0 : 1;
}
