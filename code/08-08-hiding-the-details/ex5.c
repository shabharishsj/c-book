#include <stdio.h>
#include <string.h>

enum { ADA, BOB, CLEO, DAN, EVA, PEOPLE };

struct person {
    const char *name;
    const struct person *boss;      /* NULL for the one at the top */
};

static const struct person people[PEOPLE] = {
    [ADA] = {"Ada", NULL},
    [BOB] = {"Bob", &people[ADA]},
    [CLEO] = {"Cleo", &people[ADA]},
    [DAN] = {"Dan", &people[BOB]},
    [EVA] = {"Eva", &people[DAN]}
};

static const struct person *find(const char *name)
{
    for (int i = 0; i < PEOPLE; i++) {
        if (strcmp(people[i].name, name) == 0) {
            return &people[i];
        }
    }
    return NULL;
}

static int level(const struct person *p)
{
    int steps = 0;

    while (p->boss != NULL) {
        p = p->boss;
        steps++;
    }
    return steps;
}

static const struct person *common_boss(const struct person *a, const struct person *b)
{
    int level_a = level(a);
    int level_b = level(b);

    for (; level_a > level_b; level_a--) {
        a = a->boss;
    }
    for (; level_b > level_a; level_b--) {
        b = b->boss;
    }
    while (a != b) {
        a = a->boss;
        b = b->boss;
    }
    return a;
}

static void print_chain(const struct person *p)
{
    for (; p != NULL; p = p->boss) {
        printf("%s%s", p->name, p->boss != NULL ? " -> " : "\n");
    }
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: ex5 name name\n");
        return 1;
    }

    const struct person *a = find(argv[1]);
    const struct person *b = find(argv[2]);

    if (a == NULL || b == NULL) {
        fprintf(stderr, "unknown name\n");
        return 1;
    }
    print_chain(a);
    print_chain(b);
    printf("common: %s\n", common_boss(a, b)->name);
    return 0;
}
