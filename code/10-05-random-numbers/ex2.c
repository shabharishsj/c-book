#include <assert.h>
#include <stdio.h>

enum { RAW_COUNT = 8 };                 /* raw gives 0 to 7 */

static const int *script = NULL;

static int raw(void)
{
    return *script++;
}

/* A fair number from 0 to n - 1. n is from 1 to RAW_COUNT. */
static int random_below(int n)
{
    int usable = RAW_COUNT / n * n;
    int r = 0;

    do {
        r = raw();
    } while (r >= usable);
    return r % n;
}

int main(void)
{
    const int a[] = {4, 5};
    const int b[] = {7, 6, 7, 2};
    const int c[] = {7, 0};
    const int d[] = {7, 6, 5, 3};

    script = a;
    assert(random_below(3) == 1);
    assert(random_below(3) == 2);
    script = b;
    assert(random_below(3) == 2);       /* 7, 6, 7 are thrown away */
    script = c;
    assert(random_below(8) == 7);       /* here, all are usable */
    assert(random_below(8) == 0);
    script = d;
    assert(random_below(5) == 3);       /* 7, 6, 5 are thrown away */
    printf("All tests passed.\n");
    return 0;
}
