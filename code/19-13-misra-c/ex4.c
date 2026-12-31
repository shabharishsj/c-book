#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { DEVIATIONS = 100, VIOLATIONS = 10000, RULE = 9 };
enum category { MANDATORY, REQUIRED, ADVISORY, CATEGORIES };

static const char *const names[CATEGORIES] = {"mandatory", "required", "advisory"};

struct violation {
    char rule[RULE];
    enum category category;
};

static char allowed[DEVIATIONS][RULE];
static int allowed_count;
static struct violation violations[VIOLATIONS];
static int violation_count;

static bool is_allowed(const char *rule)
{
    for (int i = 0; i < allowed_count; i++) {
        if (strcmp(allowed[i], rule) == 0) {
            return true;
        }
    }
    return false;
}

static bool parse(const char *line)
{
    char file[33] = "";
    char rule[RULE] = "";
    char category[10] = "";
    char rest[2] = "";
    int words = sscanf(line, "%32s %8s %9s %1s", file, rule, category, rest);

    if (words < 2 || strlen(rule) > 7) {
        return false;
    }
    if (strcmp(file, "allow") == 0) {
        if (words != 2 || (!is_allowed(rule) && allowed_count == DEVIATIONS)) {
            return false;
        }
        if (!is_allowed(rule)) {
            snprintf(allowed[allowed_count], RULE, "%s", rule);
            allowed_count++;
        }
        return true;
    }
    if (words != 3 || strlen(file) > 31 || violation_count == VIOLATIONS) {
        return false;
    }
    for (int i = 0; i < CATEGORIES; i++) {
        if (strcmp(category, names[i]) == 0) {
            struct violation *v = &violations[violation_count];

            snprintf(v->rule, RULE, "%s", rule);
            v->category = (enum category)i;
            violation_count++;
            return true;
        }
    }
    return false;
}

int main(void)
{
    char line[200];
    int counts[CATEGORIES] = {0};
    int deviations = 0;

    for (int number = 1; fgets(line, sizeof line, stdin) != NULL; number++) {
        if (!parse(line)) {
            fprintf(stderr, "line %d: wrong\n", number);
            return 2;
        }
    }
    for (int i = 0; i < violation_count; i++) {
        const struct violation *v = &violations[i];

        if (v->category != MANDATORY && is_allowed(v->rule)) {
            deviations++;
        } else {
            counts[v->category]++;
        }
    }

    bool ready = counts[MANDATORY] == 0 && counts[REQUIRED] == 0;

    for (int i = 0; i < CATEGORIES; i++) {
        printf("%s %d\n", names[i], counts[i]);
    }
    printf("deviations %d\n%s\n", deviations, ready ? "READY" : "NOT READY");
    return ready ? 0 : 1;
}
