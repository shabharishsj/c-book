#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { STEPS = 5 };

static int temperature = 20;
static int old[STEPS];
static int count = 0;

static void change(int value)
{
    if (count == STEPS) {
        memmove(&old[0], &old[1], (STEPS - 1) * sizeof old[0]);
        count--;
    }
    old[count] = temperature;
    count++;
    temperature = value;
}

static bool undo(void)
{
    if (count == 0) {
        return false;
    }
    count--;
    temperature = old[count];
    return true;
}

int main(void)
{
    for (int t = 21; t <= 27; t++) {
        change(t);
    }
    printf("%d\n", temperature);
    while (undo()) {
        printf("%d ", temperature);
    }
    printf("\n%d\n", undo());
    return 0;
}
