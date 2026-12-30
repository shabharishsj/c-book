#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { MAX_LINES = 200, LINE = 20, LETTERS = 26, NOWHERE = -1 };

struct line {
    char text[LINE];
    bool remains;
};

struct variable {
    bool is_volatile;
    bool known;                 /* its value is in a register */
    int pending;                /* a write that can still fall away */
};

static void forget_all(struct variable *variables)
{
    for (int i = 0; i < LETTERS; i++) {
        variables[i].known = false;
        variables[i].pending = NOWHERE;
    }
}

/* Decides about line number i, and perhaps again about an earlier write. */
static void look_at(struct line *lines, int i, struct variable *variables)
{
    char what[LINE] = "";
    char name = 'a';

    if (strcmp(lines[i].text, "call") == 0) {
        lines[i].remains = true;
        forget_all(variables);
        return;
    }
    if (sscanf(lines[i].text, "%19s %c", what, &name) != 2
        || name < 'a' || name > 'z') {
        return;
    }

    struct variable *v = &variables[name - 'a'];

    if (strcmp(what, "volatile") == 0) {
        v->is_volatile = true;
    } else if (v->is_volatile) {
        lines[i].remains = true;
    } else if (strcmp(what, "read") == 0) {
        lines[i].remains = !v->known;
        v->known = true;
    } else {
        if (v->pending != NOWHERE) {
            lines[v->pending].remains = false;
        }
        lines[i].remains = true;
        v->pending = i;
        v->known = true;
    }
}

int main(void)
{
    static struct line lines[MAX_LINES];
    struct variable variables[LETTERS] = {{false, false, NOWHERE}};
    int count = 0;

    forget_all(variables);
    while (count < MAX_LINES && fgets(lines[count].text, LINE, stdin) != NULL) {
        lines[count].text[strcspn(lines[count].text, "\n")] = '\0';
        look_at(lines, count, variables);
        count++;
    }
    for (int i = 0; i < count; i++) {
        if (lines[i].remains) {
            printf("%d: %s\n", i + 1, lines[i].text);
        }
    }
    return 0;
}
