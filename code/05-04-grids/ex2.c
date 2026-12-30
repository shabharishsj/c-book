#include <assert.h>
#include <stdio.h>

enum { TIMES = 3 };

int row_total(const int row[], int count)
{
    int total = 0;

    for (int i = 0; i < count; i++) {
        total += row[i];
    }
    return total;
}

int warmest_room(const int degrees[][TIMES], int rooms)
{
    int best = 0;

    assert(rooms > 0);
    for (int r = 1; r < rooms; r++) {
        if (row_total(degrees[r], TIMES) > row_total(degrees[best], TIMES)) {
            best = r;
        }
    }
    return best;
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
