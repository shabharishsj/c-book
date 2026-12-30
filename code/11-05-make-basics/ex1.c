#include <stdbool.h>
#include <stdio.h>

static bool must_build(int target, const int *needs, int count)
{
    if (target == 0) {
        return true;
    }
    for (int i = 0; i < count; i++) {
        if (needs[i] > target) {
            return true;
        }
    }
    return false;
}

static void report(int target, const int *needs, int count)
{
    printf("%s\n", must_build(target, needs, count) ? "build" : "up to date");
}

int main(void)
{
    const int needs[] = {10, 25, 14};

    report(20, needs, 3);
    report(30, needs, 3);
    report(0, needs, 0);
    return 0;
}
