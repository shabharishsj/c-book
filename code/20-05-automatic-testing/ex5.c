#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINES 1000

struct result {
    char commit[11];
    char name[31];
    char outcome[7];            /* "ok" or "FAILED" */
};

static int compare(const void *a, const void *b)
{
    const struct result *x = a;
    const struct result *y = b;
    int order = strcmp(x->name, y->name);

    if (order == 0) {
        order = strcmp(x->commit, y->commit);
    }
    if (order == 0) {
        order = strcmp(x->outcome, y->outcome);
    }
    return order;
}

int main(void)
{
    static struct result results[MAX_LINES];
    char line[200];
    const char *printed = "";
    size_t count = 0;
    int flaky = 0;

    while (count < MAX_LINES && fgets(line, sizeof line, stdin) != NULL) {
        struct result *r = &results[count];

        if (sscanf(line, "%10s %30s %6s", r->commit, r->name, r->outcome) == 3) {
            count++;
        }
    }
    qsort(results, count, sizeof results[0], compare);

    for (size_t i = 1; i < count; i++) {
        const struct result *before = &results[i - 1];
        const struct result *r = &results[i];

        if (strcmp(before->name, r->name) == 0 && strcmp(before->commit, r->commit) == 0
            && strcmp(before->outcome, r->outcome) != 0 && strcmp(printed, r->name) != 0) {
            printf("%s\n", r->name);
            printed = r->name;
            flaky++;
        }
    }
    printf("%d flaky\n", flaky);
    return 0;
}
