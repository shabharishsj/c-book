#include <stdio.h>

#define SQUARE(x) ((x) * (x))

static int calls;

static int measure(void)
{
    calls++;
    return calls;
}

int main(void)
{
    int result = SQUARE(measure());

    printf("%d, %d calls\n", result, calls);
    return 0;
}
