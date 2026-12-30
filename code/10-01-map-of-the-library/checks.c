#include <assert.h>
#include <limits.h>
#include <stdio.h>

static_assert(CHAR_BIT == 8, "this program needs bytes with 8 bits");
static_assert(sizeof(long long) > sizeof(int), "the sum below could overflow");

/* The average of a list. count must not be 0. */
static int average(const int *list, int count)
{
    long long sum = 0;

    assert(list != NULL && count > 0);
    for (int i = 0; i < count; i++) {
        sum += list[i];
    }
    return (int)(sum / count);
}

int main(void)
{
    const int list[] = {4, 8, 9};

    printf("%d\n", average(list, 3));
    return 0;
}
