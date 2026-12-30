#include <stdint.h>
#include <stdio.h>

constexpr int ROWS = 3;
constexpr double PI = 3.141592653589793;
constexpr uint8_t HIGH_BITS = 0xF0;

struct point {
    int x;
    int y;
};

constexpr struct point START = {4, 2};

static_assert(START.y < ROWS);

static int grid[ROWS][ROWS];

int main(void)
{
    constexpr int LAST = ROWS - 1;

    grid[LAST][0] = 7;
    switch (grid[2][0] - 4) {
    case ROWS:
        printf("three\n");
        break;
    default:
        printf("something else\n");
    }
    printf("%.2f %d %d\n", PI, HIGH_BITS, START.x);
    return 0;
}
