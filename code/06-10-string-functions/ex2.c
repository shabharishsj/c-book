#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

bool has_ending(const char *name, const char *ending)
{
    size_t n = strlen(name);
    size_t e = strlen(ending);

    return n >= e && strcmp(name + n - e, ending) == 0;
}

int main(void)
{
    assert(has_ending("hello.c", ".c"));
    assert(!has_ending("hello.cpp", ".c"));
    assert(!has_ending("c", ".c"));
    assert(has_ending("a.tar.gz", ".gz"));
    assert(has_ending(".c.c", ".c"));
    assert(has_ending("anything", ""));
    printf("All tests passed.\n");
    return 0;
}
