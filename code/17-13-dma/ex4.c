#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static bool parse(const char *text, long most, long *n)
{
    char *end = NULL;

    *n = strtol(text, &end, 10);
    return end != text && *end == '\0' && *n >= 1 && *n <= most;
}

int main(int argc, char *argv[])
{
    long half = 0;
    long rate = 0;
    char line[100];
    int count = 0;
    int late = 0;
    double finished = 0;
    double work = 0;

    if (argc != 3 || !parse(argv[1], 100000, &half) || !parse(argv[2], 1000000, &rate)) {
        fprintf(stderr, "Usage: ex4 HALF RATE\n");
        return 2;
    }

    double period = (double)half * 1e6 / (double)rate;

    while (fgets(line, sizeof line, stdin) != NULL) {
        long needed = 0;
        char rest[2] = "";

        count++;
        if (sscanf(line, "%ld %1s", &needed, rest) != 1 || needed < 0 || needed > 10000000) {
            fprintf(stderr, "line %d: wrong\n", count);
            return 2;
        }

        double ready = count * period;
        bool ok = false;

        finished = fmax(ready, finished) + (double)needed;
        work += (double)needed;
        ok = finished <= ready + period + 1e-6;
        late += !ok;
        printf("%d: ready %.0f, done %.0f, %s\n", count, ready, finished,
               ok ? "ok" : "too late");
    }
    printf("late %d of %d, load %.0f%%\n", late, count,
           count == 0 ? 0 : 100 * work / (count * period));
    return 0;
}
