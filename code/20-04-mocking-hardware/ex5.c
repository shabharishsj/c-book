#include <stdbool.h>
#include <stdio.h>

#define LIMIT_TENTHS  80
#define ALARM_MINUTES 10
#define SILENT_LIMIT   3

struct sample {
    int minute;
    int tenths;
    bool is_missing;
};

/* Begin with {0}. */
struct siren {
    int warm_since;
    int missing;                /* in a row */
    bool is_warm;
    bool is_on;
};

static bool understand(const char *line, struct sample *s)
{
    char rest = '\0';
    char dash[2];

    *s = (struct sample){0};
    if (sscanf(line, "%9d %9d%c", &s->minute, &s->tenths, &rest) == 3) {
        return rest == '\n';
    }
    s->is_missing = true;
    return sscanf(line, "%9d %1[-]%c", &s->minute, dash, &rest) == 3 && rest == '\n';
}

static void siren_tick(struct siren *a, const struct sample *s)
{
    if (s->is_missing) {
        a->missing++;
        if (a->missing >= SILENT_LIMIT && !a->is_on) {
            a->is_on = true;
            printf("%d: on, sensor silent\n", s->minute);
        }
        return;
    }
    a->missing = 0;
    if (s->tenths <= LIMIT_TENTHS) {
        a->is_warm = false;
        if (a->is_on) {
            a->is_on = false;
            printf("%d: off\n", s->minute);
        }
        return;
    }
    if (!a->is_warm) {
        a->is_warm = true;
        a->warm_since = s->minute;
    }
    if (s->minute - a->warm_since >= ALARM_MINUTES && !a->is_on) {
        a->is_on = true;
        printf("%d: on, too warm since %d\n", s->minute, a->warm_since);
    }
}

int main(void)
{
    char line[100];
    struct siren siren = {0};
    int lines = 0;
    int bad = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        struct sample s;

        lines++;
        if (understand(line, &s)) {
            siren_tick(&siren, &s);
        } else {
            bad++;
        }
    }
    printf("%d lines, %d bad\n", lines, bad);
    return 0;
}
