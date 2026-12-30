#include <assert.h>
#include <stdio.h>

int signed_value(int pattern)
{
    assert(pattern >= 0 && pattern <= 255);
    return pattern >= 128 ? pattern - 256 : pattern;
}

int main(void)
{
    assert(signed_value(0) == 0);
    assert(signed_value(127) == 127);
    assert(signed_value(128) == -128);
    assert(signed_value(255) == -1);
    assert(signed_value(251) == -5);
    printf("All tests passed.\n");
    return 0;
}
