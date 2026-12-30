#include <stdio.h>

static int numbers[2000000];

long long total(const int *list, size_t count)
{
    if (count == 0) {
        return 0;
    }
    return list[0] + total(list + 1, count - 1);
}

int main(void)
{
    numbers[5] = 7;
    printf("small: %lld\n", total(numbers, 10));
    printf("large: %lld\n", total(numbers, 2000000));
    return 0;
}
