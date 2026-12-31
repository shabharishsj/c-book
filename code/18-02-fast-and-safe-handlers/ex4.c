#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

/* A whole number from 0 to 1,000,000, perhaps with a new line behind it. */
static bool parse(const char *text, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && (*end == '\0' || *end == '\n') && *value >= 0 && *value <= 1000000;
}

int main(int argc, char *argv[])
{
    char line[100];
    long limit = 0;
    long least = 0;
    long most = 0;
    long total = 0;
    long count = 0;
    long late = 0;

    if (argc != 2 || !parse(argv[1], &limit)) {
        fprintf(stderr, "Usage: ex4 LIMIT\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        long value = 0;

        if (!parse(line, &value)) {
            fprintf(stderr, "line %ld: wrong\n", count + 1);
            return 2;
        }
        least = count == 0 || value < least ? value : least;
        most = value > most ? value : most;
        total += value;
        late += value > limit;
        count++;
    }
    printf("%ld interrupts\n", count);
    if (count == 0) {
        return 0;
    }
    printf("latency %ld to %ld us, average %.1f us\n", least, most, (double)total / (double)count);
    printf("jitter %ld us\n", most - least);
    printf("too late %ld\n", late);
    return late > 0;
}
