#include <assert.h>
#include <stdio.h>

int power(int base, int exponent)
{
    if (exponent == 0) {
        return 1;
    }
    return power(base, exponent - 1) * base;
}

int main(void)
{
    assert(power(2, 0) == 1);
    assert(power(5, 1) == 5);
    assert(power(2, 10) == 1024);
    assert(power(-3, 3) == -27);
    printf("All tests passed.\n");
    return 0;
}
