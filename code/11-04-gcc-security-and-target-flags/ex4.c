#include <stdio.h>
#include <string.h>

#define COMMON "-std=c17 -Wall -Wextra -Wpedantic "
#define COUNT(list) (sizeof (list) / sizeof (list)[0])

struct set {
    const char *name;
    const char *options;
};

static const struct set sets[] = {
    {"learning", COMMON "-g -O0 -fsanitize=address,undefined"},
    {"debug", COMMON "-g3 -Og"},
    {"release", COMMON "-g -O2 -D_FORTIFY_SOURCE=3"},
    {"chip", COMMON "-g -Os -mcpu=cortex-m3 -mthumb"},
};

static const struct set *find(const char *name)
{
    for (size_t i = 0; i < COUNT(sets); i++) {
        if (strcmp(sets[i].name, name) == 0) {
            return &sets[i];
        }
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    const struct set *set = argc == 2 ? find(argv[1]) : NULL;

    if (set == NULL) {
        fprintf(stderr, "Usage: ex4 SET\nsets:");
        for (size_t i = 0; i < COUNT(sets); i++) {
            fprintf(stderr, " %s", sets[i].name);
        }
        fprintf(stderr, "\n");
        return 2;
    }
    printf("%s\n", set->options);
    return 0;
}
