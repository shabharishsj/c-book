#include <assert.h>
#include <stdio.h>

/* Hands back the largest of three numbers. */
int largest(int a, int b, int c)
{
    if (a > b && a > c) {
        return a;
    }
    if (b > a && b > c) {
        return b;
    }
    return c;
}

int main(void)
{
    assert(largest(9, 2, 3) == 9);
    assert(largest(1, 8, 3) == 8);
    assert(largest(1, 2, 7) == 7);
    printf("All tests passed.\n");
    printf("%d\n", largest(5, 5, 1));
    return 0;
}
