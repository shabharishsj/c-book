#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_NEEDS 8
#define MAX_NAME 100

struct rule {
    const char *target;                 /* patterns, or finished names */
    const char *needs[MAX_NEEDS];
    int need_count;
};

static bool read_line(char *line, int size)
{
    if (fgets(line, size, stdin) == NULL) {
        return false;
    }
    line[strcspn(line, "\n")] = '\0';
    return true;
}

static bool split_rule(char *line, struct rule *rule)
{
    char *colon = strchr(line, ':');

    if (colon == NULL) {
        return false;
    }
    *colon = '\0';
    rule->target = line;
    rule->need_count = 0;
    for (char *word = strtok(colon + 1, " "); word != NULL;
         word = strtok(NULL, " ")) {
        if (rule->need_count == MAX_NEEDS) {
            return false;
        }
        rule->needs[rule->need_count] = word;
        rule->need_count++;
    }
    return strchr(rule->target, '%') != NULL && rule->need_count > 0;
}

/* The pattern must contain a %. */
static bool match(const char *pattern, const char *name, char stem[MAX_NAME])
{
    const char *percent = strchr(pattern, '%');
    size_t before = (size_t)(percent - pattern);
    size_t after = strlen(percent + 1);
    size_t length = strlen(name);

    if (length < before + after + 1 || length - before - after >= MAX_NAME
        || strncmp(name, pattern, before) != 0
        || strcmp(name + length - after, percent + 1) != 0) {
        return false;
    }
    memcpy(stem, name + before, length - before - after);
    stem[length - before - after] = '\0';
    return true;
}

/* Puts the stem in place of the %. false if there is no room. */
static bool fill_in(char out[MAX_NAME], const char *pattern, const char *stem)
{
    const char *percent = strchr(pattern, '%');
    int length = 0;

    if (percent == NULL) {
        length = snprintf(out, MAX_NAME, "%s", pattern);
    } else {
        length = snprintf(out, MAX_NAME, "%.*s%s%s", (int)(percent - pattern),
                          pattern, stem, percent + 1);
    }
    return length >= 0 && length < MAX_NAME;
}

static void expand(const char *recipe, const struct rule *rule)
{
    for (const char *p = recipe; *p != '\0'; p++) {
        if (*p != '$' || p[1] == '\0' || strchr("@<^$", p[1]) == NULL) {
            putchar(*p);
            continue;
        }
        p++;
        if (*p == '@') {
            printf("%s", rule->target);
        } else if (*p == '<') {
            printf("%s", rule->needs[0]);
        } else if (*p == '$') {
            putchar('$');
        } else {
            for (int i = 0; i < rule->need_count; i++) {
                printf("%s%s", i > 0 ? " " : "", rule->needs[i]);
            }
        }
    }
    printf("\n");
}

static bool build(const struct rule *pattern, const char *recipe,
                  const char *target)
{
    char stem[MAX_NAME] = "";
    char names[MAX_NEEDS][MAX_NAME];
    struct rule finished = {target, {NULL}, pattern->need_count};

    if (!match(pattern->target, target, stem)) {
        printf("No rule to make target '%s'\n", target);
        return true;
    }
    for (int i = 0; i < pattern->need_count; i++) {
        if (!fill_in(names[i], pattern->needs[i], stem)) {
            return false;
        }
        finished.needs[i] = names[i];
    }
    expand(recipe, &finished);
    return true;
}

int main(void)
{
    char rule_line[200] = "";
    char recipe[200] = "";
    char target[200] = "";
    struct rule pattern = {NULL, {NULL}, 0};
    bool good = read_line(rule_line, sizeof rule_line)
        && read_line(recipe, sizeof recipe) && split_rule(rule_line, &pattern);

    while (good && read_line(target, sizeof target)) {
        good = build(&pattern, recipe, target);
    }
    if (!good) {
        fprintf(stderr, "bad rule\n");
        return 2;
    }
    return 0;
}
