#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FULL = 1000, DEAD = 5, LARGEST = 1000000 };

struct motor {
    int value;
    int wish;
    int dead;                                   /* ms still to wait */
    int peak;
};

static void tick(struct motor *m, int ramp)
{
    int target = m->wish;
    int before = m->value;

    if (m->dead > 0) {
        m->dead--;
        return;
    }
    if ((before > 0 && target < 0) || (before < 0 && target > 0)) {
        target = 0;                             /* first only to the middle */
    }
    if (target > before) {
        m->value = target - before > ramp ? before + ramp : target;
    } else {
        m->value = before - target > ramp ? before - ramp : target;
    }
    if (m->value == 0 && before != 0 && m->wish != 0) {
        m->dead = DEAD;
    }
    if (abs(m->value) > m->peak) {
        m->peak = abs(m->value);
    }
}

int main(int argc, char *argv[])
{
    struct motor m = {0};
    char line[100];
    char *end = NULL;
    long ramp = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    long now = 0;
    int number = 0;
    bool over = false;

    if (argc != 2 || end == argv[1] || *end != '\0' || ramp < 1 || ramp > FULL) {
        fprintf(stderr, "Usage: ex5 RAMP\n");
        return 2;
    }
    while (!over && fgets(line, sizeof line, stdin) != NULL) {
        char word[8] = "";
        char rest[2] = "";
        long time = 0;
        long value = 0;

        number++;
        if (sscanf(line, "%ld %7s %1s", &time, word, rest) != 2 || time < now
            || time > LARGEST) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
        over = strcmp(word, "end") == 0;
        if (!over) {
            value = strtol(word, &end, 10);
            if (end == word || *end != '\0' || value < -FULL || value > FULL) {
                fprintf(stderr, "line %d: wrong\n", number);
                return 2;
            }
        }
        for (; now < time; now++) {
            tick(&m, (int)ramp);
        }
        printf("%ld ms: %d\n", now, m.value);
        m.wish = (int)value;
    }
    printf("peak %d\n", m.peak);
    return 0;
}
