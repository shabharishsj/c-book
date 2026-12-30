#include <assert.h>
#include <stdio.h>

enum { PAGE = 4096, PAGES = 4 };

static const long table[PAGES] = {-1, 7, 3, -1};

long translate(long virtual_address)
{
    long page = virtual_address / PAGE;
    long place = virtual_address % PAGE;

    if (virtual_address < 0 || page >= PAGES || table[page] == -1) {
        return -1;
    }
    return table[page] * PAGE + place;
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
