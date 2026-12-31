#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MOST = 30, NAME = 16, START = 12 };

struct interrupt {
    char name[NAME];
    int priority;
    long cycles;
    long every;
    long limit;
};

static bool in_range(long n, long most)
{
    return n >= 1 && n <= most;
}

static bool parse_interrupt(const char *line, struct interrupt *n)
{
    char rest[2] = "";

    return sscanf(line, "%15s %d %ld %ld %ld %1s", n->name, &n->priority, &n->cycles, &n->every,
                  &n->limit, rest) == 5
           && strcmp(n->name, "lock") != 0 && n->priority >= 0 && n->priority <= 255
           && in_range(n->cycles, 1000000) && in_range(n->every, 1000000000)
           && in_range(n->limit, 1000000000);
}

static long latency_of(const struct interrupt *all, int count, int i, long lock)
{
    long wait = START + lock;

    for (int k = 0; k < count; k++) {
        if (k != i && all[k].priority <= all[i].priority) {
            wait += all[k].cycles;
        }
    }
    return wait;
}

int main(void)
{
    struct interrupt all[MOST];
    char line[200];
    int count = 0;
    int number = 0;
    long lock = 0;
    double load = 0;
    bool ok = true;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char rest[2] = "";
        long cycles = 0;

        number++;
        if (sscanf(line, "lock %ld %1s", &cycles, rest) == 1 && in_range(cycles, 1000000)) {
            lock = cycles > lock ? cycles : lock;
        } else if (count < MOST && parse_interrupt(line, &all[count])) {
            count++;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < count; i++) {
        long wait = latency_of(all, count, i, lock);

        printf("%s: %ld of %ld %s\n", all[i].name, wait, all[i].limit,
               wait <= all[i].limit ? "ok" : "TOO LATE");
        ok = ok && wait <= all[i].limit;
        load += (double)all[i].cycles / (double)all[i].every;
    }

    int percent = (int)(load * 100 + 0.5);

    printf("load %d%%\n", percent);
    return ok && percent <= 100 ? 0 : 1;
}
