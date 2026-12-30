#include <assert.h>
#include <stdio.h>

int main(void)
{
    int level = 120;

    printf("checking\n");
    fflush(stdout);
    assert(level <= 100 && "tank overflow");
    return 0;
}
