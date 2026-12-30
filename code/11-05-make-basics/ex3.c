#include <stdbool.h>
#include <stdio.h>

struct rule {
    const char *name;
    int time;
    int needs[4];               /* ends with -1 */
};

static int now = 100;

static void update(struct rule *all, int index)
{
    struct rule *target = &all[index];
    bool build = target->time == 0;

    for (int i = 0; target->needs[i] != -1; i++) {
        const struct rule *need = &all[target->needs[i]];

        update(all, target->needs[i]);
        if (need->time > target->time) {
            build = true;
        }
    }
    if (build) {
        now++;
        target->time = now;
        printf("building %s\n", target->name);
    }
}

int main(void)
{
    struct rule all[] = {
        {"trip", 40, {1, 2, -1}},
        {"trip.o", 30, {3, 5, -1}},
        {"clock.o", 31, {4, 5, -1}},
        {"trip.c", 10, {-1}},
        {"clock.c", 50, {-1}},
        {"clock.h", 12, {-1}},
    };

    update(all, 0);
    return 0;
}
