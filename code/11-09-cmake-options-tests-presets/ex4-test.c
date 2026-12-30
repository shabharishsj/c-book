#undef NDEBUG
#include <assert.h>
#include <string.h>

#include "ex4-bar.h"

int main(void)
{
    char bar[11] = "";

    make_bar(bar, 10, 0);
    assert(strcmp(bar, "..........") == 0);
    make_bar(bar, 10, 39);
    assert(strcmp(bar, "###.......") == 0);
    make_bar(bar, 10, 250);
    assert(strcmp(bar, "##########") == 0);
    make_bar(bar, 10, -3);
    assert(strcmp(bar, "..........") == 0);
    return 0;
}
