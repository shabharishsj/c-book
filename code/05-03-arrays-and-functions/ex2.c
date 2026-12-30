#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

/* How often does wanted occur? */
size_t count_value(const int list[], size_t count, int wanted)
{
    size_t found = 0;

    for (size_t i = 0; i < count; i++) {
        if (list[i] == wanted) {
            found++;
        }
    }
    return found;
}

/* Is no element smaller than the one before it? */
bool is_sorted(const int list[], size_t count)
{
    for (size_t i = 1; i < count; i++) {
        if (list[i] < list[i - 1]) {
            return false;
        }
    }
    return true;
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
