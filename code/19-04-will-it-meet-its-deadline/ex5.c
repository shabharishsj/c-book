#include <stdbool.h>
#include <stdio.h>

enum { MOST = 30, LARGEST = 1000000 };

struct task {
    char name[17];
    long period;
    long work;
    long deadline;
    long lock;
    long response;
    bool placed;
};

static struct task tasks[MOST];
static int count;

static bool in_range(long n, long most)
{
    return n >= 1 && n <= most;
}

static bool parse(const char *line, struct task *t)
{
    char rest[2] = "";

    return sscanf(line, "%16s %ld %ld %ld %ld %1s", t->name, &t->period, &t->work, &t->deadline,
                  &t->lock, rest) == 5
           && t->name[15] == '\0' && in_range(t->period, LARGEST) && in_range(t->work, t->period)
           && in_range(t->deadline, t->period) && t->lock >= 0 && t->lock <= LARGEST;
}

/* Is task i in time, if all others that are not placed yet go before it? */
static bool fits_below(int i)
{
    struct task *t = &tasks[i];
    long r = t->work + t->lock;

    for (;;) {
        long next = t->work + t->lock;

        for (int k = 0; k < count; k++) {
            if (k != i && !tasks[k].placed) {
                next += (r + tasks[k].period - 1) / tasks[k].period * tasks[k].work;
            }
        }
        if (next > t->deadline) {
            return false;
        }
        if (next == r) {
            t->response = r;
            return true;
        }
        r = next;
    }
}

int main(void)
{
    char line[200];
    int order[MOST];

    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &tasks[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    for (int place = count - 1; place >= 0; place--) {
        int found = -1;

        for (int i = count - 1; i >= 0 && found < 0; i--) {
            if (!tasks[i].placed && fits_below(i)) {
                found = i;
            }
        }
        if (found < 0) {
            printf("impossible\n");
            return 1;
        }
        tasks[found].placed = true;
        order[place] = found;
    }
    for (int i = 0; i < count; i++) {
        printf("%s %ld\n", tasks[order[i]].name, tasks[order[i]].response);
    }
    return 0;
}
