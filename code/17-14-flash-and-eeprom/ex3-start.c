#include <stdbool.h>
#include <stdio.h>

struct entry {
    int number;                                 /* 0: erased */
    int value;
    bool valid;
};

static struct entry pages[2];
static int steps_left;

/* false: the power has failed. */
static bool step(void)
{
    return steps_left-- > 0;
}

static int newest(void)
{
    return pages[1].valid && (!pages[0].valid || pages[1].number > pages[0].number);
}

static void save(int value)
{
    int old = newest();
    int next = !old;
    int number = pages[old].number + 1;

    if (!step()) {
        return;
    }
    pages[old].valid = false;                   /* the old one is out of date */
    if (!step()) {
        return;
    }
    pages[next] = (struct entry){0};            /* erase */
    if (!step()) {
        return;
    }
    pages[next].number = number;
    pages[next].value = value;
    if (!step()) {
        return;
    }
    pages[next].valid = true;
}

int main(void)
{
    int survived = 0;

    for (int moment = 0; moment < 4; moment++) {
        pages[0] = (struct entry){.number = 7, .value = 200, .valid = true};
        pages[1] = (struct entry){.number = 6, .value = 195, .valid = true};
        steps_left = moment;
        save(210);

        const struct entry *e = &pages[newest()];

        survived += e->valid && (e->value == 200 || e->value == 210);
    }
    printf("survived %d of 4\n", survived);
    return 0;
}
