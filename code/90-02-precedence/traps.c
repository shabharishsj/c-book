#include <assert.h>
#include <stdio.h>

int main(void)
{
    int x = 6;
    int a = 1;
    int b = 0;
    int c = 0;
    int values[] = {10, 20};
    int *p = values;

    assert((x & 1 == 0) == (x & (1 == 0)) && (x & 1 == 0) != ((x & 1) == 0));
    assert((1 << 2 + 3) == 32 && ((1 << 2) + 3) == 7);
    assert(*p++ == 10 && *p == 20 && values[0] == 10);
    assert((!a == b) == ((!a) == b));
    assert((a || b && c) == 1 && ((a || b) && c) == 0);
    assert((3 < 2 < 1) == 1);
    assert(sizeof a + b == sizeof(int));
    assert(8 - 4 - 2 == 2 && 64 / 8 / 2 == 4 && -7 / 2 == -3);
    a = b = 5;
    assert(a == 5 && b == 5);
    printf("the table is right\n");
    return 0;
}
