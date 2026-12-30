#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

bool starts_with(const char text[], const char start[])
{
    for (size_t i = 0; start[i] != '\0'; i++) {
        if (text[i] != start[i]) {
            return false;
        }
    }
    return true;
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
