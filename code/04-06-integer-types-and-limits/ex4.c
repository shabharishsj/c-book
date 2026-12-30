#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

bool can_multiply(int a, int b)
{
    assert(a >= 0);
    assert(b >= 0);
    return b == 0 || a <= INT_MAX / b;
}

void test_can_multiply(void)
{
    assert(can_multiply(6, 7));
    assert(can_multiply(INT_MAX, 0));
    assert(can_multiply(INT_MAX, 1));
    assert(can_multiply(1, INT_MAX));
    assert(!can_multiply(INT_MAX, 2));
    assert(can_multiply(INT_MAX / 2, 2));
}

int main(void)
{
    int a = 0;
    int b = 0;

    test_can_multiply();

    printf("Two numbers: ");
    if (scanf("%d %d", &a, &b) != 2 || a < 0 || b < 0) {
        return 1;
    }
    if (can_multiply(a, b)) {
        printf("%d\n", a * b);
    } else {
        printf("Too large.\n");
    }
    return 0;
}
