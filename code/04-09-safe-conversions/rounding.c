#include <assert.h>
#include <stdio.h>

int round_to_int(double value)
{
    return (int)(value < 0.0 ? value - 0.5 : value + 0.5);
}

int main(void)
{
    printf("%d\n", (int)(-2.7 + 0.5));
    printf("%d\n", round_to_int(-2.7));
    assert(round_to_int(2.4) == 2);
    assert(round_to_int(2.5) == 3);
    assert(round_to_int(-2.4) == -2);
    assert(round_to_int(-2.5) == -3);
    assert(round_to_int(0.0) == 0);
    return 0;
}
