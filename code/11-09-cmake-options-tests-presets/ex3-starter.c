#include <assert.h>
#include <stdio.h>

static int clamp(int x)
{
    if (x < 0) {
        return 0;
    }
    if (x > 100) {
        return x;
    }
    return x;
}

int main(void)
{
    int checks = 0;

    printf("testing clamp\n");
    assert(clamp(-5) == 0 && ++checks);
    assert(clamp(0) == 0 && ++checks);
    assert(clamp(50) == 50 && ++checks);
    assert(clamp(100) == 100 && ++checks);
    assert(clamp(101) == 100 && ++checks);
    printf("%d checks passed\n", checks);
    return 0;
}
