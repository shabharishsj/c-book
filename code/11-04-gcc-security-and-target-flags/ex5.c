#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define MAX_FUNCTIONS 50
#define MAX_CALLS 200

struct function {
    char name[40];
    long bytes;
    int deepest;                /* the index of the next one, or -1 */
    bool on_the_way;
};

struct call {
    int from;
    int to;
};

struct program {
    struct function functions[MAX_FUNCTIONS];
    int function_count;
    struct call calls[MAX_CALLS];
    int call_count;
};

static int find(const struct program *p, const char *name)
{
    for (int i = 0; i < p->function_count; i++) {
        if (strcmp(p->functions[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static void read_program(struct program *p)
{
    char line[200] = "";

    while (fgets(line, sizeof line, stdin) != NULL) {
        char first[40] = "";
        char second[40] = "";
        long bytes = 0;

        if (sscanf(line, "stack %39s %ld", first, &bytes) == 2) {
            if (p->function_count < MAX_FUNCTIONS) {
                struct function *f = &p->functions[p->function_count];

                strcpy(f->name, first);
                f->bytes = bytes;
                f->deepest = -1;
                p->function_count++;
            }
        } else if (sscanf(line, "call %39s %39s", first, second) == 2) {
            int from = find(p, first);
            int to = find(p, second);

            if (from >= 0 && to >= 0 && p->call_count < MAX_CALLS) {
                p->calls[p->call_count] = (struct call){from, to};
                p->call_count++;
            }
        }
    }
}

/* The need of a function and everything below it. If there is a circle,
   the result is -1, and *circle is the function that was met again. */
static long need(struct program *p, int index, int *circle)
{
    struct function *f = &p->functions[index];
    long most = 0;

    if (f->on_the_way) {
        *circle = index;
        return -1;
    }
    f->on_the_way = true;
    for (int i = 0; i < p->call_count; i++) {
        if (p->calls[i].from == index) {
            long below = need(p, p->calls[i].to, circle);

            if (below < 0) {
                return -1;
            }
            if (below > most) {
                most = below;
                f->deepest = p->calls[i].to;
            }
        }
    }
    f->on_the_way = false;
    return f->bytes + most;
}

int main(void)
{
    static struct program p;
    int circle = -1;

    read_program(&p);

    int start = find(&p, "main");

    if (start < 0) {
        fprintf(stderr, "there is no main\n");
        return 1;
    }

    long total = need(&p, start, &circle);

    if (total < 0) {
        printf("no limit: recursion through %s\n", p.functions[circle].name);
        return 0;
    }
    for (int i = start; i >= 0; i = p.functions[i].deepest) {
        printf("%s %ld\n", p.functions[i].name, p.functions[i].bytes);
    }
    printf("total %ld\n", total);
    return 0;
}
