#include <assert.h>
#include <stdio.h>

int clamp(int value, int low, int high)
{
    assert(low <= high);

    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

void test_clamp(void)
{
    assert(clamp(3, 5, 30) == 5);
    assert(clamp(21, 5, 30) == 21);
    assert(clamp(40, 5, 30) == 30);
    assert(clamp(5, 5, 30) == 5);
    assert(clamp(30, 5, 30) == 30);
    assert(clamp(-7, -10, -5) == -7);
    assert(clamp(99, 8, 8) == 8);
}

int main(void)
{
    test_clamp();
    printf("All tests passed.\n");
    printf("%d %d %d\n", clamp(3, 5, 30), clamp(21, 5, 30), clamp(40, 5, 30));
    return 0;
}
