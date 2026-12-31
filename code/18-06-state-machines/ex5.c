#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { RULES = 100, STATES = 50, NAME = 16 };

struct rule {
    int from;
    int to;
    char event[NAME];
};

struct machine {
    struct rule rules[RULES];
    int count;
    char names[STATES][NAME];
    int states;
};

/* The number of the state. A new name is added. -1: no more room. */
static int state_of(struct machine *m, const char *name)
{
    for (int i = 0; i < m->states; i++) {
        if (strcmp(m->names[i], name) == 0) {
            return i;
        }
    }
    if (m->states == STATES) {
        return -1;
    }
    strcpy(m->names[m->states], name);
    m->states++;
    return m->states - 1;
}

static const struct rule *find(const struct machine *m, int state, const char *event)
{
    for (int i = 0; i < m->count; i++) {
        if (m->rules[i].from == state && strcmp(m->rules[i].event, event) == 0) {
            return &m->rules[i];
        }
    }
    return NULL;
}

static bool add_rule(struct machine *m, const char *line)
{
    char from[NAME] = "";
    char event[NAME] = "";
    char to[NAME] = "";
    char rest[2] = "";
    struct rule *r = &m->rules[m->count];

    if (m->count == RULES || sscanf(line, "%15s %15s %15s %1s", from, event, to, rest) != 3) {
        return false;
    }
    r->from = state_of(m, from);
    r->to = state_of(m, to);
    if (r->from == -1 || r->to == -1 || find(m, r->from, event) != NULL) {
        return false;
    }
    strcpy(r->event, event);
    m->count++;
    return true;
}

static void check(const struct machine *m)
{
    bool reachable[STATES] = {true};            /* state 0 is the start */
    bool way_out[STATES] = {false};
    bool changed = true;

    while (changed) {
        changed = false;
        for (int i = 0; i < m->count; i++) {
            const struct rule *r = &m->rules[i];

            if (reachable[r->from] && !reachable[r->to]) {
                reachable[r->to] = true;
                changed = true;
            }
            way_out[r->from] = way_out[r->from] || r->from != r->to;
        }
    }
    for (int i = 0; i < m->states; i++) {
        if (!reachable[i]) {
            printf("unreachable: %s\n", m->names[i]);
        }
    }
    for (int i = 0; i < m->states; i++) {
        if (!way_out[i]) {
            printf("no way out: %s\n", m->names[i]);
        }
    }
}

int main(int argc, char *argv[])
{
    static struct machine m;
    FILE *file = argc == 2 ? fopen(argv[1], "r") : NULL;
    char line[200];
    int state = 0;

    while (file != NULL && fgets(line, sizeof line, file) != NULL) {
        if (!add_rule(&m, line)) {
            fprintf(stderr, "rule %d: wrong\n", m.count + 1);
            fclose(file);
            return 2;
        }
    }
    if (file != NULL) {
        fclose(file);
    }
    if (m.count == 0) {
        fprintf(stderr, "Usage: ex5 FILE\n");
        return 2;
    }
    check(&m);
    while (fgets(line, sizeof line, stdin) != NULL) {
        char event[NAME] = "";
        const struct rule *r = NULL;

        if (sscanf(line, "%15s", event) != 1) {
            continue;
        }
        r = find(&m, state, event);
        if (r == NULL) {
            printf("%s ignores %s\n", m.names[state], event);
            continue;
        }
        printf("%s + %s -> %s\n", m.names[state], event, m.names[r->to]);
        state = r->to;
    }
    printf("ends in %s\n", m.names[state]);
    return 0;
}
