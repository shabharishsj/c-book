#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* How often does wanted occur? */
size_t count_value(const int list[], size_t count, int wanted)
{
    return 0;
}

/* Is no element smaller than the one before it? */
bool is_sorted(const int list[], size_t count)
{
    return false;
}

int main(void)
{
    int a[] = {1, 3, 3, 7};
    int b[] = {5, 4, 6};

    assert(count_value(a, 4, 3) == 2);
    assert(count_value(a, 4, 9) == 0);
    assert(count_value(a, 0, 1) == 0);
    assert(is_sorted(a, 4));
    assert(!is_sorted(b, 3));
    assert(is_sorted(b, 1));
    assert(is_sorted(b, 0));
    printf("All tests passed.\n");
    return 0;
}
