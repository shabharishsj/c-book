#include <stdbool.h>
#include <stdio.h>

struct use {
    int target;                 /* index, or -1 at the end */
    bool is_public;
};

struct target {
    const char *folder;
    struct use uses[4];
};

/* Prints what a user of this target gets. */
static void collect(const struct target *all, int index)
{
    const struct target *target = &all[index];

    printf(" %s", target->folder);
    for (int i = 0; target->uses[i].target != -1; i++) {
        if (target->uses[i].is_public) {
            collect(all, target->uses[i].target);
        }
    }
}

int main(void)
{
    const struct target all[] = {
        {"climate", {{1, true}, {2, false}, {-1, false}}},
        {"units", {{3, true}, {-1, false}}},
        {"tables", {{3, true}, {-1, false}}},
        {"types", {{-1, false}}},
    };

    for (int i = 0; i < 4; i++) {
        printf("users of %s get:", all[i].folder);
        collect(all, i);
        printf("\n");
    }
    return 0;
}
