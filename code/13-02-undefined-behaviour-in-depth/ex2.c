#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

static bool shift_left(int value, int places, int *result)
{
    if (places < 0 || places > 31 || value < 0) {
        return false;
    }
    if (value > INT_MAX >> places) {
        return false;
    }
    *result = value << places;
    return true;
}

static void show(int value, int places)
{
    int result = 0;

    if (shift_left(value, places, &result)) {
        printf("%d << %d = %d\n", value, places, result);
    } else {
        printf("%d << %d is not possible\n", value, places);
    }
}

int main(void)
{
    show(1, 4);
    show(1, 30);
    show(1, 31);
    show(3, 30);
    show(5, 32);
    show(5, -1);
    show(-1, 2);
    show(0, 31);
    return 0;
}
