#include <stdio.h>

#ifdef DEBUG
#define TRACE(...) printf(__VA_ARGS__)
#else
#define TRACE(...) ((void)0)
#endif

static int sum_to(int n)
{
    int sum = 0;

    for (int i = 1; i <= n; i++) {
        sum += i;
        TRACE("  i %d, sum %d\n", i, sum);
    }
    return sum;
}

int main(void)
{
    printf("%d\n", sum_to(3));
    return 0;
}
