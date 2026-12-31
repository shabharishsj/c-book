#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { BEATS = 10000, LIMIT = 30000 };

struct wheel {
    bool any;                                   /* there is a last pulse */
    uint16_t last;
    uint16_t period;                            /* 0: not known */
};

/* Forgets everything if the last pulse is too long ago. */
static void check_age(struct wheel *w, uint16_t now)
{
    if (w->any && (uint16_t)(now - w->last) > LIMIT) {
        w->any = false;
        w->period = 0;
    }
}

int main(void)
{
    struct wheel w = {0};
    char line[100];
    int number = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char word[8] = "";
        char rest[2] = "";
        unsigned int n = 0;

        number++;
        if (sscanf(line, "%7s %u %1s", word, &n, rest) != 2 || n > UINT16_MAX
            || (strcmp(word, "edge") != 0 && strcmp(word, "show") != 0)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }

        uint16_t now = (uint16_t)n;

        check_age(&w, now);
        if (word[0] == 's') {
            double speed = w.period == 0 ? 0 : 2.10 * BEATS / w.period * 3.6;

            printf("%.1f km/h\n", speed);
        } else if (!w.any || now != w.last) {
            w.period = w.any ? (uint16_t)(now - w.last) : 0;
            w.last = now;
            w.any = true;
        }
    }
    return 0;
}
