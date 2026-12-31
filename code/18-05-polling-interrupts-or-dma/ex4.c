#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { CYCLES = 60, LIMIT = 10 };

static bool parse(const char *text, long least, long most, long *value)
{
    char *end = NULL;

    *value = strtol(text, &end, 10);
    return end != text && *end == '\0' && *value >= least && *value <= most;
}

int main(int argc, char *argv[])
{
    char line[100];
    long clock = 0;
    long round = 0;
    int number = 0;

    if (argc != 3 || !parse(argv[1], 1000000, 1000000000, &clock)
        || !parse(argv[2], 1, 10000, &round)) {
        fprintf(stderr, "Usage: ex4 CLOCK ROUND\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[16] = "";
        char rest[2] = "";
        long per_second = 0;
        long room = 0;

        number++;
        if (sscanf(line, "%15s %ld %ld %1s", name, &per_second, &room, rest) != 3
            || per_second < 1 || per_second > 100000000 || room < 1 || room > 100000) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        double in_a_round = (double)per_second * (double)round / 1000;
        double percent = (double)per_second * CYCLES / (double)clock * 100;

        if (in_a_round <= (double)room) {
            printf("%s: polling\n", name);
        } else if (percent <= LIMIT) {
            printf("%s: interrupt (%.1f%%)\n", name, percent);
        } else {
            printf("%s: DMA\n", name);
        }
    }
    return 0;
}
