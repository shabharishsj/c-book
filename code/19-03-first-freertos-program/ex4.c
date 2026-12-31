#include <stdio.h>
#include <stdlib.h>

enum { EXTRA = 88 };                            /* TCB and notes of the heap */

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long left = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    int tasks = 0;
    int fit = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || left < 0 || left > 10000000) {
        fprintf(stderr, "Usage: ex4 HEAP\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[17] = "";
        char rest[2] = "";
        long words = 0;

        tasks++;
        if (sscanf(line, "%16s %ld %1s", name, &words, rest) != 2 || name[15] != '\0'
            || words < 1 || words > 100000) {
            fprintf(stderr, "line %d: wrong\n", tasks);
            return 2;
        }

        long bytes = (words * 4 + 7) / 8 * 8 + EXTRA;

        printf("%s: %ld bytes, ", name, bytes);
        if (bytes > left) {
            printf("NOT ENOUGH\n");
            continue;
        }
        left -= bytes;
        fit++;
        printf("%ld left\n", left);
    }
    printf("%d of %d tasks fit\n", fit, tasks);
    return fit == tasks ? 0 : 1;
}
