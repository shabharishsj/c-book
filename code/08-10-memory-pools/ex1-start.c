#include <stdio.h>

static int next[4] = {1, 2, 3, -1};
static int first = 0;

static int get(void)
{
    int i = first;

    if (i >= 0) {
        first = next[i];
    }
    return i;
}

static void put(int i)
{
    next[i] = first;
    first = i;
}

int main(void)
{
    int a = get();
    int b = get();

    printf("%d %d\n", a, b);
    put(a);
    put(b);
    printf("%d ", get());
    printf("%d ", get());
    printf("%d\n", get());
    return 0;
}
