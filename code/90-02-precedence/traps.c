#include <assert.h>
#include <stdio.h>

int main(void)
{
    int x = 6;
    int a = 2;
    int b = 1;
    int c = 0;
    int values[] = {10, 20};
    int *p = values;
    struct {
        int *m;
    } s = {values};

    assert((x & 1 == 0) == (x & (1 == 0)) && (x & 1 == 0) != ((x & 1) == 0));
    assert((1 << 2 + 3) == 32 && ((1 << 2) + 3) == 7);
    assert(*p++ == 10 && *p == 20 && values[0] == 10);
    assert(*s.m == 10);
    assert((!a == b) == 0 && (a != b) == 1);
    assert((a || b && c) == 1 && ((a || b) && c) == 0);
    assert((char)100 + 100 == 200 && (char)(100 + 100) != 200);
    assert(sizeof(char) + b == 2 && sizeof((char)a + b) == sizeof(int));
    assert((3 < 2 < 1) == 1 && (3 < 2 && 2 < 1) == 0);
    c = a == b;
    assert(c == 0);
    c = 'A' != EOF;                     /* as in c = getchar() != EOF */
    assert(c == 1);
    assert(8 - 4 - 2 == 2 && 64 / 8 / 2 == 4 && -7 / 2 == -3);
    a = b = 5;
    assert(a == 5 && b == 5);
    printf("the table is right\n");
    return 0;
}
