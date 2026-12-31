#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 10, NAME = 16, LARGEST = 1000000 };

struct job {
    char name[NAME];
    long period;
    long duration;
    long last;
    long latest;
    int runs;
};

static bool parse_job(const char *line, struct job *j)
{
    char rest[2] = "";

    *j = (struct job){0};
    return sscanf(line, "%15s %ld %ld %1s", j->name, &j->period, &j->duration, rest) == 3
           && j->period >= 1 && j->period <= LARGEST
           && j->duration >= 0 && j->duration <= LARGEST;
}

/* Runs the job if it is due. Returns how long it took, or -1. */
static long run_if_due(struct job *j, long now)
{
    long late = now - j->last - j->period;

    if (late < 0) {
        return -1;
    }
    printf("%ld %s", now, j->name);
    if (late > 0) {
        printf(" late %ld", late);
    }
    printf("\n");
    j->last += j->period;
    j->runs++;
    if (late > j->latest) {
        j->latest = late;
    }
    return j->duration;
}

int main(int argc, char *argv[])
{
    struct job jobs[MOST];
    char line[100];
    char *end = NULL;
    long limit = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    long now = 0;
    long busy = 0;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || limit < 1 || limit > LARGEST) {
        fprintf(stderr, "Usage: ex5 END\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse_job(line, &jobs[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    while (now < limit) {
        bool any = false;

        for (int i = 0; i < count; i++) {
            long took = run_if_due(&jobs[i], now);

            if (took >= 0) {
                any = true;
                now += took;
                busy += took;
            }
        }
        if (!any) {
            now++;
        }
    }
    for (int i = 0; i < count; i++) {
        printf("%s: %d runs, latest %ld ms\n", jobs[i].name, jobs[i].runs, jobs[i].latest);
    }
    printf("busy %ld%%\n", busy * 100 / now);
    return 0;
}
