#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_NAMES = 100, NAME_SIZE = 30, MAX_CALLS = 10, LINE = 300 };

struct function {
    char name[NAME_SIZE];
    bool is_ours;               /* there is a function line for it */
    bool is_safe;
    bool is_handler;
    bool reached;
    int calls[MAX_CALLS];
    int call_count;
};

struct program {
    struct function list[MAX_NAMES];
    int count;
};

/* The number of this name. Adds it if it is new. */
static int find(struct program *p, const char *name)
{
    for (int i = 0; i < p->count; i++) {
        if (strcmp(p->list[i].name, name) == 0) {
            return i;
        }
    }
    if (p->count == MAX_NAMES) {
        fprintf(stderr, "too many names\n");
        exit(EXIT_FAILURE);
    }
    snprintf(p->list[p->count].name, NAME_SIZE, "%s", name);
    return p->count++;
}

static void read_line(struct program *p, char *line)
{
    const char *what = strtok(line, " \n");
    const char *name = strtok(NULL, " \n");

    if (what == NULL || name == NULL) {
        return;
    }

    struct function *f = &p->list[find(p, name)];

    if (strcmp(what, "handler") == 0) {
        f->is_handler = true;
    } else if (strcmp(what, "safe") == 0) {
        f->is_safe = true;
    } else if (strcmp(what, "function") == 0) {
        f->is_ours = true;
        for (name = strtok(NULL, " \n"); name != NULL && f->call_count < MAX_CALLS;
             name = strtok(NULL, " \n")) {
            f->calls[f->call_count] = find(p, name);
            f->call_count++;
        }
    }
}

static void visit(struct program *p, int i)
{
    struct function *f = &p->list[i];

    if (f->reached) {
        return;                         /* also ends circles */
    }
    f->reached = true;
    for (int k = 0; k < f->call_count; k++) {
        visit(p, f->calls[k]);
    }
}

static int compare(const void *a, const void *b)
{
    const struct function *x = a;
    const struct function *y = b;

    return strcmp(x->name, y->name);
}

int main(void)
{
    static struct program p;
    char line[LINE] = "";
    bool fine = true;

    while (fgets(line, sizeof line, stdin) != NULL) {
        read_line(&p, line);
    }
    for (int i = 0; i < p.count; i++) {
        if (p.list[i].is_handler) {
            visit(&p, i);
        }
    }
    /* From here on, the numbers in calls are no longer valid. */
    qsort(p.list, (size_t)p.count, sizeof p.list[0], compare);
    for (int i = 0; i < p.count; i++) {
        const struct function *f = &p.list[i];

        if (f->reached && !f->is_ours && !f->is_safe) {
            printf("%s\n", f->name);
            fine = false;
        }
    }
    if (fine) {
        printf("all handlers are fine\n");
    }
    return 0;
}
