#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct counter {
    const char *name;
    long used;
    long flushes;
};

static void add(struct counter *c, bool flush_now)
{
    c->used++;
    if (flush_now) {
        c->flushes++;
        c->used = 0;
    }
}

int main(int argc, char *argv[])
{
    struct counter none = {.name = "none"};
    struct counter line = {.name = "line"};
    struct counter full = {.name = "full"};
    const struct counter *all[] = {&none, &line, &full};
    long size = argc == 2 ? strtol(argv[1], NULL, 10) : 0;

    if (size < 1 || size > 1000) {
        fprintf(stderr, "Usage: ex4 size (1 to 1000)\n");
        return 1;
    }
    for (int c = getchar(); c != EOF; c = getchar()) {
        add(&none, true);
        add(&line, c == '\n' || line.used + 1 == size);
        add(&full, full.used + 1 == size);
    }
    for (int i = 0; i < 3; i++) {
        long rest = all[i]->used > 0 ? 1 : 0;

        printf("%s %ld\n", all[i]->name, all[i]->flushes + rest);
    }
    return 0;
}
