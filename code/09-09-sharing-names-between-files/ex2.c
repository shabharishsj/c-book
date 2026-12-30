#include <assert.h>
#include <stdio.h>
#include "ex2-id.h"

int main(void)
{
    assert(id_total() == 0);
    assert(id_next() == 1);
    assert(id_next() == 2);
    id_restart(100);
    assert(id_next() == 100);
    assert(id_next() == 101);
    assert(id_total() == 4);
    printf("All tests passed.\n");
    return 0;
}
