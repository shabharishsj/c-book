#include <stdio.h>
#include <string.h>

#define ITEMS 5

struct item {
    char name[8];
    int pieces;
    double price;
};

static struct item shelf[ITEMS] = {
    {"screw", 500, 0.05}, {"nut", 300, 0.04}, {"bolt", 120, 0.30},
    {"hinge", 40, 1.99}, {"lock", 12, 14.5}
};

static struct item *find(const char *name)
{
    for (int i = 0; i < ITEMS; i++) {
        if (strcmp(shelf[i].name, name) == 0) {
            return &shelf[i];
        }
    }
    return NULL;
}

static void take(const char *name, int count)
{
    struct item *item = find(name);

    if (item != NULL) {
        item->pieces -= count;
    }
}

int main(void)
{
    const char *orders[] = {"nut", "bolt", "screw", "lock", "nut", "lock", "bolt"};
    const int counts[] = {100, 20, 250, 7, 50, 9, 30};

    for (int i = 0; i < 7; i++) {
        take(orders[i], counts[i]);
    }
    printf("lock: %d pieces\n", find("lock")->pieces);
    return 0;
}
