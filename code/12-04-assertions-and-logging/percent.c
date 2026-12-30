#include <assert.h>
#include <stdio.h>

/* How many percent of the size is this? size must be more than 0. */
static int percent(int part, int size)
{
    assert(size > 0 && "size comes from the settings, and is checked there");
    assert(part >= 0 && part <= size);

    int result = (int)((long long)part * 100 / size);

    assert(result >= 0 && result <= 100);
    return result;
}

int main(void)
{
    printf("%d\n", percent(5, 20));
    printf("%d\n", percent(30, 20));
    return 0;
}
