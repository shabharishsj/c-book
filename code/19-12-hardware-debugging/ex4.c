#include <stdio.h>
#include <stdlib.h>

struct range {
    long long least;
    long long most;
    long count;
};

static void add(struct range *r, long long value)
{
    r->least = r->count == 0 || value < r->least ? value : r->least;
    r->most = value > r->most ? value : r->most;
    r->count++;
}

int main(int argc, char *argv[])
{
    char line[100];
    char *end = NULL;
    long shortest = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    struct range period = {0};
    struct range high = {0};
    long long rising = -1;                      /* time of the last one, -1: none yet */
    long long before = -1;
    int level = -1;
    long edges = 0;
    long glitches = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || shortest < 0 || shortest > 1000000000) {
        fprintf(stderr, "Usage: ex4 SHORT\n");
        return 2;
    }
    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        long long time = 0;
        int next = 0;
        char rest[2] = "";

        if (sscanf(line, "%lld %d %1s", &time, &next, rest) != 2 || time <= before
            || time > 1000000000000000 || (next != 0 && next != 1) || next == level) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        before = time;
        level = next;
        if (level == 1) {
            if (rising >= 0) {
                add(&period, time - rising);
            }
            rising = time;
            edges++;
        } else if (rising >= 0) {
            add(&high, time - rising);
            glitches += time - rising < shortest;
        }
    }
    printf("%ld rising edges\n", edges);
    if (period.count > 0) {
        printf("period %lld to %lld ns\n", period.least, period.most);
    }
    if (high.count > 0) {
        printf("high %lld to %lld ns\n", high.least, high.most);
    }
    printf("%ld pulses shorter than %ld ns\n", glitches, shortest);
    return glitches > 0;
}
