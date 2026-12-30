#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool starts_with(const char text[], const char start[])
{
    return false;
}

int main(void)
{
    assert(starts_with("temperature", "temp"));
    assert(starts_with("temp", "temp"));
    assert(!starts_with("tea", "temp"));
    assert(!starts_with("tem", "temp"));
    assert(starts_with("anything", ""));
    assert(!starts_with("", "a"));
    printf("All tests passed.\n");
    return 0;
}
