#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_RULES = 100, NAME_SIZE = 60 };

struct rule {
    char name[NAME_SIZE];
    int count;
    int first;                  /* its place in the order of appearance */
};

static int compare(const void *a, const void *b)
{
    const struct rule *x = a;
    const struct rule *y = b;

    if (x->count != y->count) {
        return (x->count < y->count) - (x->count > y->count);
    }
    return (x->first > y->first) - (x->first < y->first);
}

/* Copies the name between the last brackets. false if there is none. */
static bool find_name(const char *line, char name[NAME_SIZE])
{
    const char *open = strrchr(line, '[');
    size_t length = strlen(line);

    if (open == NULL || line[length - 1] != ']') {
        return false;
    }

    int written = snprintf(name, NAME_SIZE, "%.*s",
                           (int)(line + length - open) - 2, open + 1);

    return written > 0 && written < NAME_SIZE;
}

static int count_rule(struct rule *rules, int used, const char *name)
{
    for (int i = 0; i < used; i++) {
        if (strcmp(rules[i].name, name) == 0) {
            rules[i].count++;
            return used;
        }
    }
    if (used < MAX_RULES) {
        strcpy(rules[used].name, name);
        rules[used].count = 1;
        rules[used].first = used;
        used++;
    }
    return used;
}

int main(void)
{
    static struct rule rules[MAX_RULES];
    char line[1000] = "";
    int used = 0;

    while (fgets(line, sizeof line, stdin) != NULL) {
        char name[NAME_SIZE] = "";

        line[strcspn(line, "\n")] = '\0';
        if (find_name(line, name)) {
            used = count_rule(rules, used, name);
        }
    }
    if (used == 0) {
        printf("clean\n");
        return 0;
    }
    qsort(rules, (size_t)used, sizeof rules[0], compare);
    for (int i = 0; i < used; i++) {
        printf("%d %s\n", rules[i].count, rules[i].name);
    }
    return 1;
}
