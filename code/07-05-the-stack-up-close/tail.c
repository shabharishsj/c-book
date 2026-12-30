#include <stdio.h>

static long long total(const int *list, size_t count, long long so_far)
{
    if (count == 0) {
        return so_far;
    }
    return total(list + 1, count - 1, so_far + list[0]);
}

int main(void)
{
    const int list[] = {1, 2, 3, 4};

    printf("%lld\n", total(list, 4, 0));
    return 0;
}
