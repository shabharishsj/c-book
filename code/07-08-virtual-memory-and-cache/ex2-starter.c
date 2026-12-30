#include <assert.h>
#include <stdio.h>

enum { PAGE = 4096, PAGES = 4 };

static const long table[PAGES] = {-1, 7, 3, -1};

long translate(long virtual_address)
{
    return -1;
}

int main(void)
{
    assert(translate(0) == -1);
    assert(translate(4096) == 7 * 4096);
    assert(translate(4100) == 7 * 4096 + 4);
    assert(translate(3 * 4096 - 1) == 4 * 4096 - 1);
    assert(translate(3 * 4096) == -1);
    assert(translate(100000) == -1);
    printf("All tests passed.\n");
    return 0;
}
