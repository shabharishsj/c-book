#include <stdio.h>
#include <stdlib.h>

/* A whole number from least to most, or -1. */
static long parse(const char *text, long least, long most)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    return end != text && *end == '\0' && n >= least && n <= most ? n : -1;
}

int main(int argc, char *argv[])
{
    long round = argc == 2 ? parse(argv[1], 1, 10000) : -1;
    char line[100];
    int number = 0;
    int missed = 0;

    if (round == -1) {
        fprintf(stderr, "Usage: ex4 ROUND\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        long time = 0;
        long length = 0;
        char rest[2] = "";

        number++;
        if (sscanf(line, "%ld %ld %1s", &time, &length, rest) != 2 || time < 0
            || time > 1000000 || length < 1 || length > 10000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        long look = (time + round - 1) / round * round;

        printf("at %ld: asking ", time);
        if (look < time + length) {
            printf("after %ld ms", look - time);
        } else {
            printf("missed");
            missed++;
        }
        printf(", interrupt after %ld ms\n", look - time);
    }
    printf("missed %d of %d\n", missed, number);
    return 0;
}
