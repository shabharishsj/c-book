#include <assert.h>
#include <stdio.h>

enum { TREASURE = -1, LOST = -1 };

int count_steps(const int map[], int size)
{
    int place = 0;

    for (int steps = 0; steps < size; steps++) {
        if (map[place] == TREASURE) {
            return steps;
        }
        if (map[place] < 0 || map[place] >= size) {
            return LOST;
        }
        place = map[place];
    }
    return LOST;    /* as many steps as places: a circle */
}

int main(void)
{
    const int at_start[] = {-1, 5};
    const int normal[] = {3, 4, -1, 1, 2};
    const int outside[] = {1, 7, -1};
    const int circle[] = {1, 2, 0, -1};
    const int itself[] = {0};

    assert(count_steps(at_start, 2) == 0);
    assert(count_steps(normal, 5) == 4);
    assert(count_steps(outside, 3) == LOST);
    assert(count_steps(circle, 4) == LOST);
    assert(count_steps(itself, 1) == LOST);
    printf("All tests passed.\n");
    return 0;
}
