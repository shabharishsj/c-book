#include <stdbool.h>
#include <stdio.h>

#define COUNT 6

struct section {
    const char *name;
    int size;
    int uses[4];                /* ends with -1 */
    bool kept;
};

/* Marks this section, and everything that it needs. */
static void keep(struct section *all, int index)
{
    if (all[index].kept) {
        return;
    }
    all[index].kept = true;
    for (int i = 0; all[index].uses[i] != -1; i++) {
        keep(all, all[index].uses[i]);
    }
}

int main(void)
{
    struct section all[COUNT] = {
        {"main", 40, {1, 2, -1}, false},
        {"celsius", 19, {-1}, false},
        {"print", 300, {5, -1}, false},
        {"rain_on_day", 18, {4, -1}, false},
        {"rain", 8000, {-1}, false},
        {"buffer", 64, {2, -1}, false},
    };
    int total = 0;

    keep(all, 0);
    for (int i = 0; i < COUNT; i++) {
        if (all[i].kept) {
            total += all[i].size;
        } else {
            printf("removing %s\n", all[i].name);
        }
    }
    printf("%d bytes kept\n", total);
    return 0;
}
