#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

enum { MOST = 50, NAME = 16, NUMBERS = 4 };

struct kind {
    char name[NAME];
    double per_day;                             /* in bytes */
};

static bool parse(const char *text, double *n)
{
    char *end = NULL;
    long value = strtol(text, &end, 10);

    *n = (double)value;
    return end != text && *end == '\0' && value >= 1 && value <= 1000000000;
}

int main(int argc, char *argv[])
{
    static struct kind kinds[MOST];
    double n[NUMBERS] = {0};
    char line[100];
    int count = 0;
    double total = 0;
    bool usage_ok = argc == 1 + NUMBERS;

    for (int i = 0; usage_ok && i < NUMBERS; i++) {
        usage_ok = parse(argv[1 + i], &n[i]);
    }
    if (!usage_ok) {
        fprintf(stderr, "Usage: ex4 CYCLES PAGES PAGE_BYTES YEARS\n");
        return 2;
    }
    while (fgets(line, sizeof line, stdin) != NULL) {
        long bytes = 0;
        double times = 0;
        char rest[2] = "";

        if (count == MOST
            || sscanf(line, "%15s %ld %lf %1s", kinds[count].name, &bytes, &times, rest) != 3
            || bytes < 1 || bytes > 1000000 || !(times >= 0 && times <= 1e8)) {
            fprintf(stderr, "line %d: wrong\n", count + 1);
            return 2;
        }
        kinds[count].per_day = (double)bytes * times;
        total += kinds[count].per_day;
        count++;
    }
    for (int i = 0; i < count; i++) {
        printf("%s: %.0f bytes per day (%.0f%%)\n", kinds[i].name, kinds[i].per_day,
               total > 0 ? kinds[i].per_day / total * 100 : 0);
    }
    if (total <= 0) {
        printf("lasts for ever\nok\n");
        return 0;
    }

    double years = n[0] * n[1] * n[2] / total / 365;
    bool ok = years >= n[3];

    printf("lasts %.1f years\n%s\n", years, ok ? "ok" : "too short");
    return ok ? 0 : 1;
}
