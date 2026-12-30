#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>

bool can_divide(int a, int b)
{
    return b != 0 && !(a == INT_MIN && b == -1);
}

int main(void)
{
    int a = 0;
    int b = 0;

    assert(can_divide(17, 5));
    assert(can_divide(0, 5));
    assert(!can_divide(5, 0));
    assert(!can_divide(INT_MIN, -1));
    assert(can_divide(INT_MIN, 1));

    printf("Two numbers: ");
    if (scanf("%d %d", &a, &b) != 2 || !can_divide(a, b)) {
        printf("Not possible.\n");
        return 1;
    }
    printf("%d / %d = %d, remainder %d\n", a, b, a / b, a % b);
    return 0;
}
