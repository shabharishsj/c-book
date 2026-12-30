#include <assert.h>
#include <stdio.h>

static int used = 0;

int reserve(void)
{
    used++;
    return used;
}

int main(void)
{
    assert(reserve() == 1);
    printf("%d in use\n", used);
    return 0;
}
