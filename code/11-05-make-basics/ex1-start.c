#include <stdbool.h>
#include <stdio.h>

static bool must_build(int target, const int *needs, int count)
{
    for (int i = 0; i < count; i++) {
        if (needs[i] > target) {
            return true;
        }
    }
    return false;
}

int main(void)
{
    const int needs[] = {10, 25, 14};

    printf("%d\n", must_build(20, needs, 3));
    printf("%d\n", must_build(30, needs, 3));
    printf("%d\n", must_build(0, needs, 0));
    return 0;
}
