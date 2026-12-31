#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { TIME = 1000 };

struct machine {
    int waiting;
    int done;
    int lost;
};

static int smaller(int a, int b)
{
    return a < b ? a : b;
}

static void put(struct machine *m, int packets, int queue)
{
    int fit = smaller(packets, queue - m->waiting);

    m->waiting += fit;
    m->lost += packets - fit;
}

static int pass_on(struct machine *m, int time, int work)
{
    int done = smaller(m->waiting, time / work);

    m->waiting -= done;
    m->done += done;
    return done;
}

static bool parse(const char *text, int least, int *value)
{
    char *end = NULL;
    long n = strtol(text, &end, 10);

    *value = (int)n;
    return end != text && (*end == '\0' || *end == '\n') && n >= least && n <= 1000;
}

static void report(const char *name, const struct machine *m)
{
    printf("%s: %d passed on, %d lost, %d waiting\n", name, m->done, m->lost, m->waiting);
}

int main(int argc, char *argv[])
{
    struct machine interrupts = {0};
    struct machine polling = {0};
    char line[100];
    int handler = 0;
    int work = 0;
    int queue = 0;
    int ms = 0;

    if (argc != 4 || !parse(argv[1], 1, &handler) || !parse(argv[2], 1, &work)
        || !parse(argv[3], 1, &queue)) {
        fprintf(stderr, "Usage: ex5 HANDLER WORK QUEUE\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        int arriving = 0;
        int handled = 0;
        int a = 0;
        int b = 0;

        ms++;
        if (!parse(line, 0, &arriving)) {
            fprintf(stderr, "line %d: wrong\n", ms);
            return 2;
        }
        handled = smaller(arriving, TIME / handler);
        interrupts.lost += arriving - handled;
        put(&interrupts, handled, queue);
        a = pass_on(&interrupts, TIME - handled * handler, work);

        put(&polling, arriving, queue);
        b = pass_on(&polling, TIME, work);
        printf("ms %d: %d arrive, interrupts %d, polling %d\n", ms, arriving, a, b);
    }
    report("interrupts", &interrupts);
    report("polling", &polling);
    return 0;
}
