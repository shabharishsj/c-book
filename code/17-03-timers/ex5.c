#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { INTERRUPT = 1u << 5, PERIODIC = 1u << 6, ON = 1u << 7, TOP = 65535 };

struct timer {
    uint32_t load;
    uint32_t value;
    uint32_t control;
    uint32_t phase;                             /* beats in the prescaler */
    bool flag;
    unsigned int interrupts;
};

static uint32_t prescaler_of(uint32_t control)
{
    static const uint32_t values[4] = {1, 16, 256, 256};

    return values[control >> 2 & 3u];
}

static void run(struct timer *t, uint32_t beats)
{
    uint32_t prescaler = prescaler_of(t->control);
    uint32_t begin = t->control & PERIODIC ? t->load : TOP;
    uint32_t steps = 0;

    if ((t->control & ON) == 0) {
        return;
    }
    steps = (t->phase + beats) / prescaler;
    t->phase = (t->phase + beats) % prescaler;
    if (steps <= t->value) {
        t->value -= steps;                      /* the round is not over */
        return;
    }
    steps -= t->value + 1;                      /* this one is over */
    steps %= begin + 1;                         /* complete rounds change nothing */
    t->value = begin - steps;
    if (!t->flag && (t->control & INTERRUPT)) {
        t->interrupts++;
    }
    t->flag = true;
}

int main(void)
{
    struct timer t = {.value = TOP};
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[10] = "";
        char rest[2] = "";
        unsigned int n = 0;
        int count = sscanf(line, "%9s %u %1s", word, &n, rest);

        number++;
        if (count == 2 && strcmp(word, "load") == 0 && n <= TOP) {
            t.load = n;
            t.value = n;
        } else if (count == 2 && strcmp(word, "beats") == 0 && n <= 1000000000) {
            run(&t, n);
        } else if (count == 1 && strcmp(word, "clear") == 0) {
            t.flag = false;
        } else if (count == 1 && strcmp(word, "show") == 0) {
            printf("value %u, flag %d, interrupts %u\n", (unsigned)t.value, t.flag,
                   t.interrupts);
        } else if (sscanf(line, "control %x %1s", &n, rest) == 1) {
            t.control = n;
            t.phase = 0;
        } else {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    return 0;
}
