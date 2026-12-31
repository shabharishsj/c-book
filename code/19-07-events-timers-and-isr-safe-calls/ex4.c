#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 20, LARGEST = 1000000 };

struct timer {
    char name[17];
    long period;
    long due;
    bool again;
};

static bool parse(const char *line, struct timer *t)
{
    char kind[7] = "";
    char rest[2] = "";

    if (sscanf(line, "%16s %6s %ld %1s", t->name, kind, &t->period, rest) != 3
        || strlen(t->name) > 15) {
        return false;
    }
    t->again = strcmp(kind, "every") == 0;
    t->due = t->period;
    return (t->again || strcmp(kind, "once") == 0) && t->period >= 1 && t->period <= LARGEST;
}

int main(int argc, char *argv[])
{
    struct timer timers[MOST] = {0};
    char line[100];
    char *end = NULL;
    long last = argc == 2 ? strtol(argv[1], &end, 10) : -1;
    int count = 0;

    if (argc != 2 || end == argv[1] || *end != '\0' || last < 0 || last > LARGEST) {
        fprintf(stderr, "Usage: ex4 END\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        if (count == MOST || !parse(line, &timers[count])) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        count++;
    }
    for (;;) {
        struct timer *next = NULL;

        for (int i = 0; i < count; i++) {
            if (next == NULL || timers[i].due < next->due) {
                next = &timers[i];
            }
        }
        if (next == NULL || next->due > last) {
            return 0;
        }
        printf("%ld %s\n", next->due, next->name);
        next->due = next->again ? next->due + next->period : LONG_MAX;
    }
}
