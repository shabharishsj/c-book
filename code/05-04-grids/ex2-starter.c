#include <assert.h>
#include <stdio.h>

enum { TIMES = 3 };

int warmest_room(const int degrees[][TIMES], int rooms)
{
    return -1;
}

int main(void)
{
    const int house[4][TIMES] = {
        {18, 19, 18},
        {21, 23, 22},
        {25, 20, 20},
        {15, 16, 15}
    };
    const int cold[2][TIMES] = {{-5, -6, -7}, {-4, -5, -6}};

    assert(warmest_room(house, 4) == 1);
    assert(warmest_room(house, 1) == 0);
    assert(warmest_room(cold, 2) == 1);
    printf("All tests passed.\n");
    return 0;
}
